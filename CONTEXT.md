# OCT Acquisition

The PS-OCT acquisition app: it turns raw spectra from the instrument into processed volumes and en-face maps, one tile at a time.

## Volumes and depth

**Tile**:
One stage position's worth of acquired B-scans, recorded as one volume.
_Avoid_: scan, volume (when you mean the stage position)

**B-scan**:
One frame of a tile: a 2D slice of lateral position by depth.
_Avoid_: frame (in domain discussion), slice

**Processed depth**:
The depth axis of a processed volume, holding half of the raw spectral sample count.
_Avoid_: Z, axial size

**Flipped depth**:
The orientation of processed depth, where the index increases toward the top of the image.
_Avoid_: reversed depth, inverted Z

## Surface finding

**Surface**:
The detected tissue top for each lateral column, expressed as an index in flipped depth.
_Avoid_: boundary, edge

**Per-B-scan surface finding**:
Finding the surface independently in each B-scan as it arrives.
_Avoid_: SurfaceFind2, 2D surface

**Whole-tile surface finding**:
Finding the surface once across all B-scans of a tile, after the last one arrives.
_Avoid_: SurfaceFind3, 3D surface

**Search bounds**:
The range of flipped depth searched for the surface: a start that skips the autocorrelation artifact, and an end just short of the last depth index.
_Avoid_: search window, search start/end pixel

**Coarse search**:
The first search over the full search bounds, whose median gives one reference surface depth.

**Refined search**:
The second search, limited to a refine range around the coarse reference depth.
_Avoid_: refinement window

**Second angle**:
The tilted acquisition geometry, which uses a narrower refine range.

## Recording

**Recording session manifest**:
The `recording_session_*.json` file that records the calibration and en-face settings used for a recording. It is a record for people and tools; opticstream does not read it.
_Avoid_: metadata JSON, session JSON

**Recording session**:
The span from pressing Record until the tile limit is reached, Stop is pressed, or an error occurs; every TTL re-arm between tiles stays inside it. For preview, the span from Scan to Stop.
_Avoid_: run, acquisition (when you mean the whole span)

**Re-arm**:
Starting the next tile's recording inside the same recording session, after the stage handshake.
_Avoid_: restart

**Ring overrun**:
A frame whose ring-buffer slot was reused before a recorder wrote it, so the file got other data.
_Avoid_: dropped frame (that is processing skipping a frame)
