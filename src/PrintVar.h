#ifndef PRINTVAR_H
#define PRINTVAR_H

#include <QDebug>

namespace print_var_detail
{

// Print one captured source expression and its value using Qt's debug stream.
// Keeping this helper templated lets QDebug handle built-in and Qt value types.
template <typename T>
inline void PrintVarValue(const char* variableName, const T& value)
{
    qDebug().noquote().nospace() << variableName << " = " << value;
}

} // namespace print_var_detail

// A function cannot recover the caller's variable name, so this wrapper
// stringizes the expression and evaluates its value exactly once.
#define PrintVar(variable) \
    ::print_var_detail::PrintVarValue(#variable, (variable))

#endif // PRINTVAR_H
