# JKX offline model export

Supply the three original ONNX files in the local Luminous Setup/models
directory, the two Kim2091 checkpoints in a second directory and a local
[pnnx 20261020](https://github.com/pnnx/pnnx/releases/tag/20261020)
executable. See [model provenance](../../../LICENSES/jkx-upscale.txt)
for the source releases and redistribution status. Exact filenames and
SHA-256 digests are in [models.json](models.json).

The tested Windows x64 environment used Python 3.12.3, CPU PyTorch 2.8.0,
torchvision 0.23.0, spandrel 0.4.2, safetensors 0.8.0 and numpy 2.5.5.
From the repository root, run

```text
python tools/build/upscale/package.py --onnx <Setup/models> --weights <checkpoints> --pnnx <executable>
```

The exporter runs offline. Windows limits the export process and its
children to 6 GiB of private committed memory. Other hosts need their own
resource limits. The script checks source hashes before loading and
verifies the ten archived ncnn payloads against the reference hashes
before replacing `.tmp/jkxUpscale.pk4`. Floating-point differences on
other toolchains may fail this check. Investigate any mismatch before
updating the reference. The reference archive SHA-256 is
`fd17d5722ff02eb901154456576ead8c48521cdd9b6418a1a84f4a1554d6a666`.

The SPAN upscaler and both material generators use pnnx FP32 export.
V3 and V4 use 160-pixel square inputs and require the native LabGrid
and LabMatMul layers respectively. Every graph uses in0 and out0.
The archive contains generated models and provenance only.
