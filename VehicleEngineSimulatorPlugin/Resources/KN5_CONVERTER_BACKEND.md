# KN5 converter backend

The supplied `KN5-to-Unreal-converter-main` archive can be used as the KN5 backend for this plugin.

## What was verified

The archive's `tests/test_end_to_end.py` passed in the sandbox. It verified synthetic KN5 conversion, glTF output, texture/material conversion, collision and physical-surface assignment, actor placement, and idempotent re-import using a simulated Unreal module.

## Runtime arrangement

The plugin does not copy or reimplement the converter. Configure `FKn5ConverterSettings` with the directory containing the supplied converter:

- `PythonExecutable`: `python` or an absolute Python path
- `ConverterRoot`: directory containing `kn5conv.py`
- `UnrealImportScript`: `unreal/ue_import_track.py`
- `OutputDirectory`: generated manifest/glTF/texture output directory

`UKn5ConverterBridge` validates the paths and builds two commands:

1. Desktop conversion: `python kn5conv.py <track-folder> <output-folder>`
2. Unreal Editor import: `py ue_import_track.py <manifest.json> --dest /Game/Vehicles`

The bridge only builds and validates commands. It does not execute arbitrary external processes from Runtime. Execution belongs in the Editor module after an explicit user action, where output logs, cancellation, and failure reporting can be handled safely.

## Supported scope from the supplied backend

- Standard unencrypted KN5 signature `sc6969`
- KN5 versions accepted by the supplied reader
- Track and car conversion paths
- Meshes, node transforms, textures, materials, surfaces, layouts, and glTF output
- Unreal Editor Python import path for static meshes, materials, physical materials, levels, and Chaos vehicle scaffolding

## Limitations

- Protected/encrypted KN5 is refused; no decryption is attempted.
- The native reader rejects files larger than 512 MiB, individual textures larger than 128 MiB, aggregate texture data larger than 256 MiB, more than 2,000,000 vertices, more than 6,000,000 indices, more than 262,144 bones, more than 100,000 nodes, or hierarchy deeper than 128 levels. These limits prevent untrusted counts from driving unbounded allocations; exceeding them is an import error, not a partial/successful read.
- Vertex attributes and transforms must be finite, mesh indices and material IDs must be in range, and unrecognized bytes after the node tree are rejected.
- The converter is an external Python two-step backend, not yet an in-process C++ parser.
- Unreal Python Editor Script and glTF/Interchange support must be enabled in the target UE project.
- The supplied backend has its own documented limitations, including some animation, CSP extension, packed physics data, and rotation handling cases.
- The archive did not include an explicit license file. Keep it as a separately supplied dependency until its redistribution license is confirmed; do not silently vendor it into the public plugin source.
