#!/usr/bin/env python3
"""Generate an interactive HTML map of the OCTAcquisition application source.

The map lists every project class (bases, signals, slots, methods, member variables) and every
function (docstring, parameters, return type). Each function body is reduced to its flow: the
project functions it calls, the signals it emits, the connections it makes and the early returns,
in execution order and grouped by the if/loop/switch blocks they sit in. Qt connections link each
emitted signal to its listeners, so a process can be followed across threads and classes.

Parsing uses libclang (``pip install libclang``) against the Qt and ``sw/`` headers, so calls are
resolved to the exact overload and class; nothing is compiled or linked.

Usage:
    python tools/code_map/generate_code_map.py [--out tools/code_map/code_map.html] [--qt C:/Qt/5.15.2/msvc2015_64]
"""

import argparse
import json
import re
import sys
import time
from pathlib import Path

import clang.cindex as ci
from clang.cindex import CursorKind as K
from clang.cindex import TypeKind

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
SRC = REPO / "src"
SW = REPO / "sw"

# Bundled third-party code: parsed for types, shown as library calls rather than mapped.
THIRD_PARTY_DIRS = ("qvtkwidget", "qtsingleapplication")
THIRD_PARTY_STEMS = ("qcustomplot", "vtkrgbacolortransferfunction")

QT_MODULES = ["QtCore", "QtGui", "QtWidgets", "QtOpenGL", "QtWebSockets", "QtPrintSupport", "QtNetwork"]

CALL_LIKE_SKIP = re.compile(r"^(operator|~)")
CONN_TYPES = ["BlockingQueuedConnection", "QueuedConnection", "DirectConnection", "UniqueConnection",
              "AutoConnection"]


def norm(path):
    return str(path).replace("\\", "/").lower()


def pro_files(pro_path):
    """SOURCES and HEADERS listed in the qmake project."""
    text = re.sub(r"#[^\n]*", "", pro_path.read_text(encoding="utf-8", errors="replace"))
    out = {"SOURCES": [], "HEADERS": []}
    for var in out:
        for match in re.finditer(var + r"\s*\+?=((?:[^\n]*\\\n)*[^\n]*)", text):
            out[var] += [f for f in re.split(r"[\s\\]+", match.group(1)) if f]
    return out


def compile_args(qt_dir):
    qt = qt_dir.replace("\\", "/")
    sw = str(SW).replace("\\", "/")
    src = str(SRC).replace("\\", "/")
    includes = [qt + "/include", qt + "/mkspecs/win32-msvc"] + [qt + "/include/" + m for m in QT_MODULES] + [
        src, src + "/QVTKWidget", src + "/qtsingleapplication",
        sw + "/vtk5.10.1_x64/include/vtk-5.10", sw + "/vtk5.10.1_x64/bin", sw + "/fftw3_x64",
        sw + "/nifti2.0.0_x64/include/nifti", sw + "/zlib_x64/include",
        sw + "/Sapera/Classes/Basic", sw + "/Sapera/Include", sw + "/NI/C/Include",
        "C:/AlazarTech/ATS-SDK/25.1.0/Samples_C/Include",
    ]
    return ["-x", "c++", "-std=c++17", "--target=x86_64-pc-windows-msvc", "-fms-compatibility",
            "-fms-extensions", "-fdelayed-template-parsing", "-Wno-everything",
            # Mark signals:/slots: sections so methods can be classified (qobjectdefs.h hook).
            "-DQT_ANNOTATE_ACCESS_SPECIFIER(x)=__attribute__((annotate(#x)))",
            # _MT/_DLL: MSVC's /MD runtime, which the Sapera headers check for.
            "-D_MT", "-D_DLL", "-DUNICODE", "-D_UNICODE", "-DWIN32", "-D_WIN64", "-DQT_CORE_LIB", "-DQT_GUI_LIB",
            "-DQT_WIDGETS_LIB"] + ["-I" + i for i in includes]


class SourceCache:
    def __init__(self):
        self.data = {}
        self.lines = {}

    def raw(self, fname):
        key = norm(fname)
        if key not in self.data:
            try:
                self.data[key] = Path(fname).read_bytes()
            except OSError:
                self.data[key] = b""
        return self.data[key]

    def text(self, extent):
        start, end = extent.start, extent.end
        if not start.file or not end.file or norm(start.file.name) != norm(end.file.name):
            return ""
        return self.raw(start.file.name)[start.offset:end.offset].decode("utf-8", "replace")

    def file_lines(self, fname):
        key = norm(fname)
        if key not in self.lines:
            self.lines[key] = self.raw(fname).decode("utf-8", "replace").splitlines()
        return self.lines[key]


def one_line(text, limit=110):
    text = re.sub(r"//[^\n]*", " ", text)
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"\s+", " ", text).strip()
    return text if len(text) <= limit else text[: limit - 1] + "…"


def clean_comment(raw):
    """Strip comment markers; return (text, {param: desc}, returns)."""
    lines = []
    for line in raw.splitlines():
        line = line.strip()
        line = re.sub(r"^(/\*\*?|\*/|///?<?|//!<?|\*(?!/))", "", line).strip()
        line = re.sub(r"\*/$", "", line).strip()
        lines.append(line)
    params, returns, body = {}, "", []
    current = None
    for line in lines:
        m = re.match(r"[@\\]param(?:\[[^\]]*\])?\s+(\w+)\s*(.*)", line)
        r = re.match(r"[@\\]returns?\s*(.*)", line)
        if m:
            current = ("p", m.group(1))
            params[m.group(1)] = m.group(2)
        elif r:
            current = ("r", None)
            returns = r.group(1)
        elif re.match(r"[@\\](file|brief)\b", line):
            current = None
            rest = re.sub(r"[@\\](file|brief)\s*", "", line)
            if rest and not line.startswith(("@file", "\\file")):
                body.append(rest)
        elif line and current and line[:1] not in "@\\":
            if current[0] == "p":
                params[current[1]] += " " + line
            else:
                returns += " " + line
        else:
            current = None if not line else current
            body.append(line)
    text = "\n".join(body).strip()
    text = re.sub(r"\n{3,}", "\n\n", text)
    return text, params, returns.strip()


class CodeMap:
    def __init__(self, project_files, cache):
        self.project = project_files          # normalized paths of mapped files
        self.cache = cache
        self.syms = {}                        # id -> record
        self.usr = {}                         # usr -> id
        self.classes_done = set()
        self.bodies_done = set()
        self.conns = []
        self.counter = 0

    # ---------------------------------------------------------------- helpers
    def in_project(self, cursor):
        loc = cursor.location
        return bool(loc.file) and norm(loc.file.name) in self.project

    def rel(self, fname):
        try:
            return str(Path(fname).resolve().relative_to(REPO)).replace("\\", "/")
        except ValueError:
            return str(fname).replace("\\", "/")

    def new_id(self, prefix):
        self.counter += 1
        return f"{prefix}{self.counter}"

    def qualified(self, cursor):
        parts = []
        c = cursor
        while c is not None and c.kind != K.TRANSLATION_UNIT:
            if c.spelling:
                parts.append(c.spelling)
            c = c.semantic_parent
        return "::".join(reversed(parts))

    def doc(self, cursor):
        """Doc comment: Doxygen comment, else the // lines directly above, else a trailing //."""
        if cursor.raw_comment:
            return clean_comment(cursor.raw_comment)
        loc = cursor.extent.start
        if not loc.file:
            return "", {}, ""
        lines = self.cache.file_lines(loc.file.name)
        i = loc.line - 2
        block = []
        while i >= 0:
            s = lines[i].strip()
            if s.startswith("//") and not s.startswith("//    ") and not re.match(r"//\s*[\w:<>*&]+\s+\w+\(.*\);?\s*$", s):
                block.insert(0, s)
                i -= 1
            elif s.startswith("*") or s.endswith("*/"):
                break
            else:
                break
        if block:
            return clean_comment("\n".join(block))
        return self.trailing(cursor), {}, ""

    def trailing(self, cursor):
        end = cursor.extent.end
        if not end.file:
            return ""
        lines = self.cache.file_lines(end.file.name)
        if end.line - 1 >= len(lines):
            return ""
        rest = lines[end.line - 1][end.column - 1:]
        m = re.search(r"//+<?\s?(.*)", rest)
        return m.group(1).strip() if m else ""

    @staticmethod
    def unwrap(cursor):
        while cursor.kind in (K.UNEXPOSED_EXPR, K.PAREN_EXPR, K.CSTYLE_CAST_EXPR) and len(list(cursor.get_children())) == 1:
            cursor = next(cursor.get_children())
        return cursor

    @staticmethod
    def class_decl_of_type(t):
        t = t.get_canonical()
        while t.kind in (TypeKind.POINTER, TypeKind.LVALUEREFERENCE, TypeKind.RVALUEREFERENCE):
            t = t.get_pointee().get_canonical()
        decl = t.get_declaration()
        if decl.kind in (K.CLASS_DECL, K.STRUCT_DECL, K.CLASS_TEMPLATE):
            return decl
        return None

    # ---------------------------------------------------------------- symbols
    def class_id(self, cursor):
        if cursor is None:
            return None
        cursor = cursor.get_definition() or cursor
        usr = cursor.get_usr()
        if usr in self.usr:
            return self.usr[usr]
        if not self.in_project(cursor) or not cursor.is_definition():
            return None
        return self.add_class(cursor)

    def add_class(self, cursor):
        usr = cursor.get_usr()
        if usr in self.usr:
            return self.usr[usr]
        cid = self.new_id("c")
        self.usr[usr] = cid
        text, _, _ = self.doc(cursor)
        rec = {"id": cid, "kind": "class" if cursor.kind != K.STRUCT_DECL else "struct",
               "name": cursor.spelling, "qual": self.qualified(cursor),
               "file": self.rel(cursor.location.file.name), "line": cursor.location.line,
               "doc": text, "bases": [], "members": [], "fields": [], "enums": [], "qobject": False}
        self.syms[cid] = rec
        role = None
        access = "private" if cursor.kind == K.CLASS_DECL else "public"
        for child in cursor.get_children():
            if child.kind == K.CXX_BASE_SPECIFIER:
                base = child.referenced
                bid = self.class_id(base) if base is not None else None
                rec["bases"].append({"id": bid, "name": child.type.spelling.replace("class ", "")})
            elif child.kind == K.CXX_ACCESS_SPEC_DECL:
                access = child.access_specifier.name.lower()
                ann = [a.displayname for a in child.get_children() if a.kind == K.ANNOTATE_ATTR]
                role = "signal" if "qt_signal" in ann else "slot" if "qt_slot" in ann else None
            elif child.kind in (K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_TEMPLATE, K.CONVERSION_FUNCTION):
                mid = self.add_function(child, role=role, access=access, class_id=cid)
                if mid not in rec["members"]:
                    rec["members"].append(mid)
            elif child.kind in (K.FIELD_DECL, K.VAR_DECL):
                text, _, _ = self.doc(child)
                rec["fields"].append({"name": child.spelling, "type": child.type.spelling, "access": access,
                                      "static": child.kind == K.VAR_DECL, "line": child.location.line,
                                      "doc": self.trailing(child) or text})
            elif child.kind == K.ENUM_DECL:
                rec["enums"].append({"name": child.spelling or "(anonymous)",
                                     "values": [e.spelling for e in child.get_children() if e.kind == K.ENUM_CONSTANT_DECL]})
            elif child.kind == K.CALL_EXPR and child.spelling == "Q_OBJECT":
                rec["qobject"] = True
            elif child.kind in (K.CLASS_DECL, K.STRUCT_DECL) and child.is_definition() and child.spelling:
                self.add_class(child)
        if any(c.kind == K.CXX_METHOD and c.spelling == "metaObject" for c in cursor.get_children()):
            rec["qobject"] = True
        return cid

    def function_id(self, cursor):
        """Id for a project function referenced from a call (declaration may be in a header)."""
        if cursor is None:
            return None
        usr = cursor.get_usr()
        if usr in self.usr:
            return self.usr[usr]
        decl = cursor.canonical
        if not (self.in_project(decl) or self.in_project(cursor)):
            return None
        parent = decl.semantic_parent
        if parent is not None and parent.kind in (K.CLASS_DECL, K.STRUCT_DECL, K.CLASS_TEMPLATE):
            cid = self.class_id(parent)
            if usr in self.usr:
                return self.usr[usr]
            return self.add_function(decl, class_id=cid)
        return self.add_function(decl)

    def add_function(self, cursor, role=None, access=None, class_id=None):
        usr = cursor.get_usr()
        fid = self.usr.get(usr)
        if fid is None:
            fid = self.new_id("f")
            self.usr[usr] = fid
            kind = {K.CONSTRUCTOR: "constructor", K.DESTRUCTOR: "destructor"}.get(cursor.kind, "method" if class_id else "function")
            params = []
            for arg in cursor.get_arguments():
                ptext = self.cache.text(arg.extent)
                default = ptext.split("=", 1)[1].strip() if "=" in ptext else ""
                params.append({"type": arg.type.spelling, "name": arg.spelling, "default": default})
            self.syms[fid] = {
                "id": fid, "kind": kind, "role": role, "name": cursor.spelling,
                "qual": self.qualified(cursor), "class": class_id, "access": access,
                "params": params,
                "returns": "" if kind in ("constructor", "destructor") else cursor.result_type.spelling,
                "static": cursor.is_static_method(), "virtual": cursor.is_virtual_method(),
                "pure": cursor.is_pure_virtual_method(), "const": cursor.is_const_method(),
                "file": self.rel(cursor.location.file.name) if cursor.location.file else "",
                "line": cursor.location.line, "doc": "", "pdoc": {}, "rdoc": "",
                "def": None, "body": None, "overrides": None, "overridden_by": [],
            }
        rec = self.syms[fid]
        if role and not rec["role"]:
            rec["role"] = role
        if access and not rec["access"]:
            rec["access"] = access
        if class_id and not rec["class"]:
            rec["class"] = class_id
        text, pdoc, rdoc = self.doc(cursor)
        if text and not rec["doc"]:
            rec["doc"] = text
        for k, v in pdoc.items():
            rec["pdoc"].setdefault(k, v)
        if rdoc and not rec["rdoc"]:
            rec["rdoc"] = rdoc
        # Prefer parameter names from the definition (headers often omit them).
        if cursor.is_definition():
            for p, arg in zip(rec["params"], cursor.get_arguments()):
                if arg.spelling and not p["name"]:
                    p["name"] = arg.spelling
            if usr not in self.bodies_done and self.in_project(cursor):
                self.bodies_done.add(usr)
                rec["def"] = {"file": self.rel(cursor.location.file.name), "line": cursor.location.line}
                body = next((c for c in cursor.get_children() if c.kind == K.COMPOUND_STMT), None)
                if body is not None:
                    # Bodies can nest (an inline header method found while mapping another body).
                    saved = (self.current_fn, self.current_class)
                    self.current_fn = fid
                    self.current_class = cursor.semantic_parent
                    rec["body"] = self.flow(body)
                    self.current_fn, self.current_class = saved
        return fid

    # ---------------------------------------------------------------- flow
    def flow(self, node):
        items = []
        self.visit(node, items)
        return items

    def block(self, kind, label, nodes, items, line=None):
        sub = []
        for n in nodes:
            if n is not None:
                self.visit(n, sub)
        if sub:
            items.append({"t": "block", "k": kind, "label": label, "line": line, "items": sub})
        return bool(sub)

    def visit(self, node, items):
        kind = node.kind
        if kind == K.IF_STMT:
            self.visit_if(node, items, "if")
        elif kind in (K.FOR_STMT, K.WHILE_STMT, K.CXX_FOR_RANGE_STMT, K.DO_STMT):
            children = list(node.get_children())
            if kind == K.DO_STMT:
                label = "do … while (" + one_line(self.cache.text(children[-1].extent), 80) + ")" if len(children) > 1 else "do … while"
            else:
                body = children[-1] if children else None
                head = self.cache.text(node.extent)
                if body is not None:
                    head = head[: max(0, body.extent.start.offset - node.extent.start.offset)]
                label = one_line(head, 100)
            self.block("loop", label, children, items, node.location.line)
        elif kind == K.SWITCH_STMT:
            children = list(node.get_children())
            cond = children[0] if children else None
            label = "switch (" + one_line(self.cache.text(cond.extent), 80) + ")" if cond else "switch"
            if cond is not None:
                self.visit(cond, items)
            sub = []
            for body in children[1:]:
                self.visit_switch_body(body, sub)
            if sub:
                items.append({"t": "block", "k": "switch", "label": label, "line": node.location.line, "items": sub})
        elif kind == K.CONDITIONAL_OPERATOR:
            children = list(node.get_children())
            if len(children) == 3:
                cond = one_line(self.cache.text(children[0].extent), 80)
                self.visit(children[0], items)
                self.block("if", "if (" + cond + ")  [?:]", [children[1]], items, node.location.line)
                self.block("else", "else  [?:]", [children[2]], items, node.location.line)
            else:
                for c in children:
                    self.visit(c, items)
        elif kind == K.CXX_TRY_STMT:
            children = list(node.get_children())
            self.block("try", "try", children[:1], items, node.location.line)
            for c in children[1:]:
                self.visit(c, items)
        elif kind == K.CXX_CATCH_STMT:
            children = list(node.get_children())
            decl = next((c for c in children if c.kind == K.VAR_DECL), None)
            label = "catch (" + (one_line(self.cache.text(decl.extent), 60) if decl else "…") + ")"
            self.block("catch", label, [c for c in children if c.kind != K.VAR_DECL], items, node.location.line)
        elif kind == K.RETURN_STMT:
            for c in node.get_children():
                self.visit(c, items)
            items.append({"t": "return", "text": one_line(self.cache.text(node.extent), 90), "line": node.location.line})
        elif kind == K.LAMBDA_EXPR:
            lid = self.add_lambda(node)
            items.append({"t": "lambda", "fn": lid, "line": node.location.line})
        elif kind == K.CALL_EXPR:
            self.visit_call(node, items)
        else:
            for c in node.get_children():
                self.visit(c, items)

    def visit_if(self, node, items, word):
        children = list(node.get_children())
        if len(children) < 2:
            for c in children:
                self.visit(c, items)
            return
        # Children before the ')' closing "if (" are the condition; then the then- and else-branch.
        close = self.paren_close(node)
        cond_nodes = [c for c in children if close is not None and c.extent.start.offset < close]
        branches = [c for c in children if c not in cond_nodes]
        if not cond_nodes or not branches:
            cond_nodes, branches = children[:1], children[1:]
        then_node = branches[0]
        else_node = branches[1] if len(branches) > 1 else None
        cond_text = one_line(" ".join(self.cache.text(c.extent) for c in cond_nodes), 90)
        for c in cond_nodes:
            self.visit(c, items)
        had_then = self.block("if", f"{word} ({cond_text})", [then_node], items, node.location.line)
        if else_node is not None:
            if else_node.kind == K.IF_STMT:
                sub = []
                self.visit_if(else_node, sub, "else if")
                items.extend(sub)
            else:
                label = "else" if had_then else f"if !({cond_text})"
                self.block("else", label, [else_node], items, else_node.location.line)

    @staticmethod
    def paren_close(node):
        """Byte offset of the ')' that closes the first '(' of a statement, or None."""
        depth = 0
        for tok in node.get_tokens():
            if tok.spelling == "(":
                depth += 1
            elif tok.spelling == ")":
                depth -= 1
                if depth == 0:
                    return tok.extent.start.offset
        return None

    def visit_switch_body(self, body, items):
        if body.kind != K.COMPOUND_STMT:
            self.visit(body, items)
            return
        current = None
        for stmt in body.get_children():
            if stmt.kind in (K.CASE_STMT, K.DEFAULT_STMT):
                labels = []
                inner = stmt
                while inner.kind in (K.CASE_STMT, K.DEFAULT_STMT):
                    kids = list(inner.get_children())
                    if inner.kind == K.CASE_STMT:
                        labels.append("case " + one_line(self.cache.text(kids[0].extent), 50))
                        inner = kids[1] if len(kids) > 1 else None
                    else:
                        labels.append("default")
                        inner = kids[0] if kids else None
                    if inner is None:
                        break
                current = {"t": "block", "k": "case", "label": ", ".join(labels), "line": stmt.location.line, "items": []}
                items.append(current)
                if inner is not None:
                    self.visit(inner, current["items"])
            elif current is not None:
                self.visit(stmt, current["items"])
            else:
                self.visit(stmt, items)
        items[:] = [i for i in items if i.get("t") != "block" or i["items"]]

    def add_lambda(self, node):
        saved_fn, saved_cls = self.current_fn, self.current_class
        lid = self.new_id("l")
        owner = self.syms[saved_fn]
        rec = {"id": lid, "kind": "lambda", "role": None, "name": "lambda",
               "qual": owner["qual"] + "::lambda@" + str(node.location.line), "class": owner.get("class"),
               "access": None, "params": [], "returns": "", "static": False, "virtual": False, "pure": False,
               "const": False, "file": self.rel(node.location.file.name), "line": node.location.line,
               "doc": "Lambda defined in " + owner["qual"] + ". It runs when invoked (for example when its signal fires), not where it is defined.",
               "pdoc": {}, "rdoc": "", "def": {"file": self.rel(node.location.file.name), "line": node.location.line},
               "body": None, "overrides": None, "overridden_by": [], "parent": saved_fn,
               "capture": one_line(self.cache.text(node.extent).split("{", 1)[0], 80)}
        for c in node.get_children():
            if c.kind == K.PARM_DECL:
                rec["params"].append({"type": c.type.spelling, "name": c.spelling, "default": ""})
        self.syms[lid] = rec
        body = next((c for c in node.get_children() if c.kind == K.COMPOUND_STMT), None)
        rec["body"] = self.flow(body) if body is not None else []
        self.current_fn, self.current_class = saved_fn, saved_cls
        return lid

    # ---------------------------------------------------------------- calls
    def visit_call(self, node, items):
        ref = node.referenced
        name = node.spelling
        parent_name = ref.semantic_parent.spelling if ref is not None and ref.semantic_parent is not None else ""
        if ref is not None and name in ("connect", "disconnect") and parent_name in ("QObject",) or (
                ref is not None and name in ("connect", "disconnect") and ref.semantic_parent is not None
                and self.class_derives_qobject(ref.semantic_parent)):
            self.visit_connect(node, items, name)
            return
        if ref is not None and name == "invokeMethod" and parent_name == "QMetaObject":
            self.visit_invoke(node, items)
            return
        if ref is not None and name == "singleShot" and parent_name == "QTimer":
            self.visit_single_shot(node, items)
            return
        for c in node.get_children():
            self.visit(c, items)
        if ref is None:
            text = one_line(self.cache.text(node.extent), 60)
            if name and not CALL_LIKE_SKIP.match(name):
                items.append({"t": "ext", "name": name, "text": text, "line": node.location.line})
            return
        if ref.kind in (K.CXX_METHOD, K.FUNCTION_DECL, K.CONSTRUCTOR, K.FUNCTION_TEMPLATE, K.DESTRUCTOR, K.CONVERSION_FUNCTION):
            fid = self.function_id(ref)
            if fid is not None:
                rec = self.syms[fid]
                entry = {"t": "emit" if rec["role"] == "signal" else "call", "fn": fid, "line": node.location.line}
                if rec["kind"] == "constructor":
                    entry["t"] = "new"
                args = one_line(self.cache.text(node.extent), 140)
                entry["text"] = args
                items.append(entry)
                return
            if ref.kind == K.CONSTRUCTOR or CALL_LIKE_SKIP.match(ref.spelling or ""):
                return
            items.append({"t": "ext", "name": self.qualified(ref), "line": node.location.line,
                          "text": one_line(self.cache.text(node.extent), 90)})

    def class_derives_qobject(self, cursor):
        seen = 0
        stack = [cursor]
        while stack and seen < 50:
            c = stack.pop()
            seen += 1
            if c is None:
                continue
            if c.spelling == "QObject":
                return True
            for b in c.get_children():
                if b.kind == K.CXX_BASE_SPECIFIER and b.referenced is not None:
                    stack.append(b.referenced)
        return False

    def endpoint_class(self, expr):
        expr = self.unwrap(expr)
        decl = self.class_decl_of_type(expr.type)
        if decl is None:
            for c in expr.walk_preorder():
                if c.kind == K.CXX_THIS_EXPR:
                    decl = self.class_decl_of_type(c.type)
                    break
        return decl

    def resolve_member(self, class_cursor, member_name, nargs, want=None):
        """Find a project method by name in a class or its bases; returns (id, owner name)."""
        stack = [class_cursor]
        seen = set()
        while stack:
            c = stack.pop(0)
            if c is None:
                continue
            c = c.get_definition() or c
            if c.get_usr() in seen:
                continue
            seen.add(c.get_usr())
            cid = self.class_id(c)
            if cid is not None:
                candidates = [self.syms[m] for m in self.syms[cid]["members"] if self.syms[m]["name"] == member_name]
                if candidates:
                    if want:
                        pref = [m for m in candidates if m["role"] == want]
                        candidates = pref or candidates
                    exact = [m for m in candidates if nargs is None or len(m["params"]) == nargs]
                    pick = (exact or candidates)[0]
                    return pick["id"], c.spelling
            for b in c.get_children():
                if b.kind == K.CXX_BASE_SPECIFIER and b.referenced is not None:
                    stack.append(b.referenced)
        return None, class_cursor.spelling if class_cursor is not None else ""

    def endpoint(self, arg, cls, kind_hint):
        """Signal/slot endpoint from a SIGNAL()/SLOT() string or &Class::member argument."""
        text = self.cache.text(arg.extent)
        m = re.search(r"\b(SIGNAL|SLOT)\s*\(\s*([\w:]+)\s*\(([^)]*)\)", text)
        if m:
            name = m.group(2).split("::")[-1]
            sig = m.group(3).strip()
            nargs = 0 if not sig else sig.count(",") + 1
            want = "signal" if m.group(1) == "SIGNAL" else None
            fid, owner = self.resolve_member(cls, name, nargs, want) if cls is not None else (None, "")
            return {"fn": fid, "name": f"{name}({sig})", "cls": owner or (cls.spelling if cls else "?"),
                    "is_signal": m.group(1) == "SIGNAL"}
        for c in arg.walk_preorder():
            if c.kind == K.LAMBDA_EXPR:
                return {"lambda": self.add_lambda(c), "name": "lambda", "cls": ""}
            if c.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and c.referenced is not None and c.referenced.kind == K.CXX_METHOD:
                ref = c.referenced
                fid = self.function_id(ref)
                owner = ref.semantic_parent.spelling if ref.semantic_parent is not None else ""
                role = self.syms[fid]["role"] if fid else None
                return {"fn": fid, "name": ref.spelling, "cls": owner, "is_signal": role == "signal",
                        "ext": None if fid else self.qualified(ref)}
        return {"fn": None, "name": one_line(text, 60), "cls": cls.spelling if cls is not None else ""}

    def conn_type(self, args):
        for a in args:
            t = self.cache.text(a.extent)
            found = [ct.replace("Connection", "") for ct in CONN_TYPES if ct in t]
            if found:
                return "+".join(found)
        return "Auto"

    def visit_connect(self, node, items, word):
        args = list(node.get_arguments())
        texts = [self.cache.text(a.extent) for a in args]
        if not args:
            return
        # The signal is a SIGNAL() string or a &Class::member pointer; only the member form of
        # connect() (sender is this) puts it first.
        member_ptr = re.compile(r"^\s*&\s*[\w:]+::\w+\s*$")
        sig_idx = next((i for i, t in enumerate(texts) if re.search(r"\bSIGNAL\s*\(", t)
                        or (i >= 1 and member_ptr.match(t))), 1)
        sender = self.endpoint_class(args[0]) if sig_idx >= 1 else None
        this_cls = self.current_class if self.current_class is not None and self.current_class.kind in (K.CLASS_DECL, K.STRUCT_DECL) else None
        if sig_idx == 0:  # member connect(SIGNAL, ...) form with this as sender
            sender = this_cls
        sig = self.endpoint(args[sig_idx], sender, "signal") if sig_idx < len(args) else {"name": "?"}
        rest = args[sig_idx + 1:]
        receiver, slot_arg, extra = None, None, []
        if rest:
            first = self.cache.text(rest[0].extent)
            if re.search(r"\b(SLOT|SIGNAL)\s*\(", first) or any(c.kind == K.LAMBDA_EXPR for c in rest[0].walk_preorder()):
                receiver, slot_arg, extra = this_cls, rest[0], rest[1:]
                if any(c.kind == K.LAMBDA_EXPR for c in rest[0].walk_preorder()):
                    receiver = None
            elif len(rest) >= 2:
                receiver, slot_arg, extra = self.endpoint_class(rest[0]), rest[1], rest[2:]
                if receiver is None and not re.search(r"\b(SLOT|SIGNAL)\s*\(", self.cache.text(rest[1].extent)):
                    for c in rest[1].walk_preorder():
                        if c.kind in (K.DECL_REF_EXPR, K.MEMBER_REF_EXPR) and c.referenced is not None and c.referenced.kind == K.CXX_METHOD:
                            receiver = c.referenced.semantic_parent
                            break
        slot = self.endpoint(slot_arg, receiver, "slot") if slot_arg is not None else {"name": "?"}
        if sender is None and sig.get("fn"):
            owner = self.syms[sig["fn"]].get("class")
            sig["cls"] = self.syms[owner]["name"] if owner else sig.get("cls", "")
        conn = {"id": len(self.conns), "kind": word,
                "sender": {"cls": sender.spelling if sender is not None else sig.get("cls", "?"),
                           "id": self.class_id(sender) if sender is not None else None,
                           "expr": one_line(texts[0], 60) if sig_idx >= 1 else "this"},
                "signal": sig, "receiver": {"cls": receiver.spelling if receiver is not None else slot.get("cls", ""),
                                            "id": self.class_id(receiver) if receiver is not None else None,
                                            "expr": one_line(self.cache.text(rest[0].extent), 60) if rest and slot_arg is not rest[0] else "this"},
                "slot": slot, "type": self.conn_type(extra), "where": self.current_fn, "line": node.location.line,
                "file": self.rel(node.location.file.name)}
        self.conns.append(conn)
        items.append({"t": word, "conn": conn["id"], "line": node.location.line})

    def visit_invoke(self, node, items):
        args = list(node.get_arguments())
        if len(args) < 2:
            return
        cls = self.endpoint_class(args[0])
        text = self.cache.text(args[1].extent)
        m = re.search(r'"(\w+)"', text)
        fid = None
        name = one_line(text, 50)
        if m and cls is not None:
            fid, _ = self.resolve_member(cls, m.group(1), None)
            name = m.group(1)
        else:
            ep = self.endpoint(args[1], cls, "slot")
            fid, name = ep.get("fn"), ep.get("name")
        items.append({"t": "invoke", "fn": fid, "name": name, "cls": cls.spelling if cls is not None else "",
                      "type": self.conn_type(args[2:]), "line": node.location.line,
                      "text": one_line(self.cache.text(node.extent), 120)})

    def visit_single_shot(self, node, items):
        args = list(node.get_arguments())
        delay = one_line(self.cache.text(args[0].extent), 30) if args else "?"
        target = {"fn": None, "name": "?"}
        if len(args) >= 3:
            target = self.endpoint(args[2], self.endpoint_class(args[1]), "slot")
        elif len(args) == 2:
            target = self.endpoint(args[1], None, "slot")
        items.append({"t": "timer", "fn": target.get("fn"), "lambda": target.get("lambda"),
                      "name": target.get("name"), "delay": delay, "line": node.location.line})

    # ---------------------------------------------------------------- driver
    def visit_tu(self, tu):
        def walk(cursor):
            for c in cursor.get_children():
                if not c.location.file or norm(c.location.file.name) not in self.project:
                    continue
                if c.kind == K.NAMESPACE or c.kind == K.UNEXPOSED_DECL or c.kind == K.LINKAGE_SPEC:
                    walk(c)
                elif c.kind in (K.CLASS_DECL, K.STRUCT_DECL) and c.is_definition() and c.spelling:
                    self.add_class(c)
                elif c.kind in (K.CXX_METHOD, K.CONSTRUCTOR, K.DESTRUCTOR, K.FUNCTION_DECL, K.FUNCTION_TEMPLATE, K.CONVERSION_FUNCTION):
                    parent = c.semantic_parent
                    cid = self.class_id(parent) if parent is not None and parent.kind in (K.CLASS_DECL, K.STRUCT_DECL) else None
                    self.current_fn = None
                    self.add_function(c, class_id=cid)
        walk(tu.cursor)

    def link_overrides(self):
        for cid, cls in [(k, v) for k, v in self.syms.items() if v["kind"] in ("class", "struct")]:
            for mid in cls["members"]:
                m = self.syms[mid]
                if m["kind"] != "method":
                    continue
                key = (m["name"], tuple(p["type"] for p in m["params"]))
                stack = [b["id"] for b in cls["bases"] if b["id"]]
                seen = set()
                while stack:
                    bid = stack.pop(0)
                    if bid in seen:
                        continue
                    seen.add(bid)
                    base = self.syms[bid]
                    hit = next((self.syms[x] for x in base["members"]
                                if self.syms[x]["name"] == key[0]
                                and tuple(p["type"] for p in self.syms[x]["params"]) == key[1]
                                and self.syms[x]["virtual"]), None)
                    if hit is not None:
                        m["overrides"] = hit["id"]
                        hit["overridden_by"].append(mid)
                        break
                    stack += [b["id"] for b in base["bases"] if b["id"]]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--out", default=str(HERE / "code_map.html"))
    ap.add_argument("--qt", default="C:/Qt/5.15.2/msvc2015_64", help="Qt kit directory (headers only)")
    ap.add_argument("--json", help="also write the extracted data as JSON")
    opts = ap.parse_args()

    files = pro_files(SRC / "OCT.pro")
    def third_party(f):
        p = norm(f)
        return any("/" + d + "/" in "/" + p for d in THIRD_PARTY_DIRS) or Path(p).stem in THIRD_PARTY_STEMS
    sources = [SRC / f for f in files["SOURCES"] if f.endswith((".cpp", ".cxx")) and not third_party(f)]
    headers = [SRC / f for f in files["HEADERS"] if not third_party(f)]
    project = {norm(p.resolve()) for p in sources + headers if p.exists()}
    sources = [s for s in sources if s.exists()]

    cache = SourceCache()
    cmap = CodeMap(project, cache)
    cmap.current_fn = None
    cmap.current_class = None
    index = ci.Index.create()
    args = compile_args(opts.qt)
    diagnostics = {}
    start = time.time()
    for n, path in enumerate(sources, 1):
        print(f"[{n}/{len(sources)}] {path.name}", flush=True)
        tu = index.parse(str(path), args=args,
                         options=ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD | ci.TranslationUnit.PARSE_INCOMPLETE)
        errors = [d for d in tu.diagnostics if d.severity >= ci.Diagnostic.Error]
        if errors:
            diagnostics[path.name] = [f"{d.location.file}:{d.location.line}: {d.spelling}" for d in errors[:5]]
            print(f"    {len(errors)} parse error(s); first: {diagnostics[path.name][0]}", flush=True)
        cmap.visit_tu(tu)
    cmap.link_overrides()

    files_index = {}
    for s in cmap.syms.values():
        if s["kind"] in ("class", "struct"):
            files_index.setdefault(s["file"], {"classes": [], "functions": []})["classes"].append(s["id"])
        elif s["kind"] in ("function",) and s["file"]:
            files_index.setdefault(s["file"], {"classes": [], "functions": []})["functions"].append(s["id"])
    data = {"repo": REPO.name, "generated": time.strftime("%Y-%m-%d %H:%M"), "syms": cmap.syms,
            "conns": cmap.conns, "files": files_index, "diagnostics": diagnostics,
            "sources": [str(p.relative_to(REPO)).replace("\\", "/") for p in sources]}
    payload = json.dumps(data, separators=(",", ":"), ensure_ascii=False).replace("</", "<\\/")
    template = (HERE / "code_map_template.html").read_text(encoding="utf-8")
    out = Path(opts.out)
    out.write_text(template.replace("/*__CODE_MAP_DATA__*/null", payload), encoding="utf-8")
    if opts.json:
        Path(opts.json).write_text(json.dumps(data, indent=1, ensure_ascii=False), encoding="utf-8")
    nfun = sum(1 for s in cmap.syms.values() if s["kind"] not in ("class", "struct"))
    ncls = sum(1 for s in cmap.syms.values() if s["kind"] in ("class", "struct"))
    print(f"Mapped {ncls} classes, {nfun} functions, {len(cmap.conns)} connect/disconnect calls "
          f"from {len(sources)} sources in {time.time() - start:.0f} s -> {out}")
    if diagnostics:
        print(f"Parse errors in {len(diagnostics)} file(s); calls there may be partly unresolved.")


if __name__ == "__main__":
    sys.exit(main())
