# JKX offline model export

Kim2091 publishes [SPAN Neutral](https://github.com/Kim2091/PBRify_Remix/tree/190db5378909749bdbad0f951b5724ba066ea32d/Extras/Alternate_Models)
and [Normal V3 and Roughness V2](https://github.com/Kim2091/PBRify_Remix/tree/190db5378909749bdbad0f951b5724ba066ea32d/Models)
as PyTorch checkpoints. Place these three files alongside the
[V3](https://github.com/Kim2091/Kim2091-Models/releases/tag/4x-PBRify_RPLKSRd_V3)
and [V4](https://github.com/Kim2091/Kim2091-Models/releases/tag/4x-PBRify_UpscalerV4)
upscaler checkpoints in one directory. See [model provenance](../../../LICENSES/jkx-upscale.txt)
and [models.json](models.json) for the exact filenames and SHA-256 digests.

The tested Windows x64 environment used Python 3.12.3, CPU PyTorch 2.8.0,
torchvision 0.23.0, spandrel 0.4.2, safetensors 0.8.0 and numpy 2.5.5.
From the repository root, run

```text
python tools/build/upscale/package.py --weights <checkpoints>
```

The exporter runs offline. Windows limits the export process and its
children to 6 GiB of private committed memory. Other hosts need their own
resource limits. The script checks source hashes before loading and
verifies the ten archived ncnn payloads against the reference hashes
before replacing `.tmp/jkx_upscale.pk4`. Floating-point differences on
other toolchains may fail this check. Investigate any mismatch before
updating the reference. The reference archive SHA-256 is
`8fdf0e8f0f53452e227abc037b336d037c66817425702bebe3d0c037cf6cce4e`.

All five networks export directly to FP32 ncnn. The SPAN upscaler and
both material generators use variable-size inputs. The exporter folds the
trained branches after loading each checkpoint and preserves the in-place
SiLU result used by the final attention block.
V3 and V4 use 160-pixel square inputs and require the native LabGrid
and LabMatMul layers respectively. Every graph uses in0 and out0.
The archive contains generated models and provenance only.
