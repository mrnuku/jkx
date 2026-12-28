# Copyright (C) 2026 JKX
"""Lower the pinned PBRify checkpoints directly into FP32 ncnn graphs."""

from collections import Counter

import safetensors.torch
import spandrel
import torch
from torch import nn

D = 160
N = D * D


@torch.no_grad()
def export(name, source, output):
    torch.set_num_threads(6)
    torch.manual_seed(42)
    if source.suffix == ".pth":
        state = torch.load(source, weights_only=True, map_location="cpu")
    else:
        state = safetensors.torch.load_file(source)
    model = spandrel.ModelLoader().load_from_state_dict(state).model.eval()
    with (output / "model.bin").open("wb") as stream:
        graph = Graph(stream, output / "model.param")
        build = {"v3": graph.v3, "v4": graph.v4, "span": graph.span,
                 "normal": graph.span, "roughness": graph.span}[name]
        graph.save(build(model, graph.op("Input", [])))


class Graph:
    def __init__(self, weights, param):
        self.lines = []
        self.weights = weights
        self.param = param
        self.masks = {}

    def put(self, *xs):
        for x in xs:
            if x is None:
                continue
            if isinstance(x, bytes):
                self.weights.write(x)
            else:
                x.detach().numpy().astype("<f4").tofile(self.weights)

    def op(self, kind, x, args=""):
        name = "b" + str(len(self.lines))
        self.lines.append((kind, [x] if isinstance(x, str) else x, name, args))
        return name

    def save(self, y):

        cnt = Counter(x for _, args, _, _ in self.lines for x in args)
        first = "b0" if cnt["b0"] > 1 else "in0"
        out = []
        blobs = 0
        for kind, ins, z, a in self.lines:
            sources = []
            for x in ins:
                if cnt[x] > 1:
                    sources.append(x + "_" + str(cnt[x]))
                    cnt[x] -= 1
                else:
                    sources.append(first if x == "b0" else x)
            # Emit one distinct ncnn blob per consumer. Input and output have stable names.
            name = (
                "in0"
                if kind == "Input"
                else "out0"
                if z == y
                else z + ("raw" if cnt[z] > 1 else "")
            )
            out.append(f"{kind} l{z} {len(ins)} 1 {' '.join(sources)} {name} {a}")
            blobs += 1
            if cnt[z] > 1:
                outs = [z] + [z + "_" + str(i) for i in range(2, cnt[z] + 1)]
                out.append(f"Split s{z} 1 {cnt[z]} {name} " + " ".join(outs))
                blobs += len(outs)

        self.param.write_text(
            f"7767517\n{len(out)} {blobs}\n" + "\n".join(out) + "\n", newline="\n"
        )

    def conv(self, x, m, activation=0):
        k = m.weight.shape[-1] if m.weight.dim() == 4 else 1
        group = getattr(m, "groups", 1)
        self.put(bytes(4), m.weight, m.bias)
        return self.op(
            "Convolution" if group == 1 else "ConvolutionDepthWise",
            x,
            f"0={m.weight.shape[0]} 1={k} 4={k // 2} 5={int(m.bias is not None)} 6={m.weight.numel()} 7={group} 9={activation}",
        )

    def add(self, a, b):
        return self.op("BinaryOp", [a, b], "0=0")

    def mul(self, a, b):
        return self.op("BinaryOp", [a, b], "0=2")

    def scalar(self, x, v, kind=2):
        return self.op("BinaryOp", x, f"0={kind} 1=1 2={v}")

    def mem(self, t):
        self.put(t)
        return self.op(
            "MemoryData",
            [],
            " ".join(f"{i}={n}" for i, n in enumerate(reversed(t.shape))),
        )

    def crop(self, x, start, end, axis=0):
        return self.op("Crop", x, f"-23309=1,{start} -23310=1,{end} -23311=1,{axis}")

    def cat(self, xs, axis=0):
        return self.op("Concat", xs, f"0={axis}")

    def shuffle(self, x, k):
        return self.op("PixelShuffle", x, f"0={k} 1=0")

    def span(self, m, x):
        if m.is_norm:
            raise ValueError("Expected unnormalized PBRify SPAN inputs")
        # Training checkpoints may contain stale eval_conv parameters.
        # Fold the residual and training branches from the loaded weights.
        def fused(source, layer):
            layer.update_params()
            return self.conv(source, layer.eval_conv)

        feature = fused(x, m.conv_1)
        y = feature
        for i in range(1, 7):
            block = getattr(m, f"block_{i}")
            # SPAB applies SiLU in place. Its last block exposes the activated
            # first convolution to the final four-way concatenation.
            first = self.op("Swish", fused(y, block.c1_r))
            second = self.op("Swish", fused(first, block.c2_r))
            residual = fused(second, block.c3_r)
            gate = self.scalar(self.op("Sigmoid", residual), 0.5, kind=1)
            y = self.mul(self.add(residual, y), gate)
            if i == 1:
                skip = y
        merged = self.cat([feature, fused(y, m.conv_2), skip, first])
        output = self.conv(self.conv(merged, m.conv_cat), m.upsampler[0])
        return self.shuffle(output, m.upsampler[1].upscale_factor)

    def v3(self, m, x):
        # DySample predicts four XY displacement fields on the 4x output grid.
        y = self.conv(x, m.feats[0])
        for b in list(m.feats)[1:-1]:
            if isinstance(b, (nn.Dropout2d, nn.Dropout)):
                continue
            z = self.conv(self.conv(y, b.channel_mixer[0], 5), b.channel_mixer[2])
            z = self.cat(
                [self.conv(self.crop(z, 0, 16), b.lk.conv), self.crop(z, 16, 64)]
            )
            z = self.conv(self.mul(z, self.conv(z, b.attn.f[0], 4)), b.refine)
            self.put(b.norm.weight, b.norm.bias)
            y = self.add(y, self.op("GroupNorm", z, "0=4 1=64 2=1e-5 3=1"))
        a = m.to_img
        y = self.add(self.conv(y, m.feats[-1]), self.repeat(x))
        offset = self.add(
            self.scalar(
                self.mul(self.conv(y, a.offset), self.conv(y, a.scope, 4)), 0.5
            ),
            self.mem(a.init_pos[0]),
        )
        grid = self.shuffle(offset, 4)
        com = torch.arange(D).repeat_interleave(4) + 0.5
        base = self.mem(torch.stack(torch.meshgrid(com, com, indexing="xy")))
        sampled = []
        for i in range(4):
            coord = self.cat([self.crop(grid, i, i + 1), self.crop(grid, i + 4, i + 5)])
            coord = self.scalar(self.scalar(self.add(coord, base), 2 / D), -1, 0)
            sampled.append(
                self.op(
                    "LabGrid",
                    [self.crop(y, i * 12, i * 12 + 12), coord],
                    "0=1 1=2 2=0 3=1",
                )
            )
        return self.conv(self.cat(sampled), a.end_conv)

    def repeat(self, x):
        m = nn.Conv2d(3, 48, 1, bias=False)
        m.weight.copy_(torch.eye(3).repeat_interleave(16, 0).view(48, 3, 1, 1))
        return self.conv(x, m)

    def shape(self, x, *dims):
        return self.op(
            "Reshape", x, " ".join(f"{i}={n}" for i, n in enumerate(reversed(dims)))
        )

    def tr(self, x, order=1):
        return self.op("Permute", x, f"0={order}")

    def norm(self, x, m):
        t = self.tr(self.shape(x, 180, N))
        self.put(m.weight, m.bias)
        return self.shape(
            self.tr(self.op("LayerNorm", t, "0=180 1=1e-5 2=1")), 180, D, D
        )

    def seq(self, x, m):
        for i, b in enumerate(m):
            if isinstance(b, nn.Conv2d):
                if i + 1 < len(m) and isinstance(m[i + 1], nn.BatchNorm2d):
                    b = torch.nn.utils.fusion.fuse_conv_bn_eval(b, m[i + 1])
                x = self.conv(x, b)
            elif isinstance(b, nn.BatchNorm2d):
                pass
            elif isinstance(b, nn.AdaptiveAvgPool2d):
                x = self.shape(self.op("Pooling", x, "0=1 4=1"), 180, 1, 1)
            elif isinstance(b, nn.GELU):
                x = self.op("GELU", x, "0=0")
            elif isinstance(b, nn.LeakyReLU):
                x = self.op("ReLU", x, "0=0.01")
            elif isinstance(b, nn.PixelShuffle):
                x = self.shuffle(x, b.upscale_factor)
            else:
                raise TypeError(b)
        return x

    def roll(self, x, sh, sw):
        for i, s in enumerate([sh, sw], 1):
            if s:
                cut = (-s) % D
                x = self.cat([self.crop(x, cut, D, i), self.crop(x, 0, cut, i)], i)
        return x

    def mm(self, x, y):
        return self.op("LabMatMul", [x, y], "0=0")

    def soft(self, x):
        return self.op("Softmax", x, "0=2 1=1")

    def spatial(self, parts, a, index, shift):
        # Flatten each 256-pixel window into three heads. Reuse shifted masks across groups.
        b = a.attns[index]
        h, w = b.H_sp, b.W_sp
        hb, wb = D // h, D // w
        nw = hb * wb
        sh, sw = (h // 2, w // 2) if shift else (0, 0)

        def win(x):
            x = self.roll(self.crop(x, index * 90, (index + 1) * 90), -sh, -sw)
            x = self.tr(self.shape(x, 90 * D, wb, w), 2)
            x = self.tr(self.shape(x, wb, 90, hb * 256), 2)
            x = self.tr(self.shape(x, 3, 30, nw * 256))
            return self.shape(
                self.tr(self.shape(x, 3, nw, 256 * 30), 2), nw * 3, 256, 30
            )

        q, k, v = map(win, parts)
        score = self.mm(self.scalar(q, b.scale), self.tr(k))
        bias = (
            b.pos(b.rpe_biases)[b.relative_position_index.flatten()]
            .view(256, 256, 3)
            .permute(2, 0, 1)
        )
        score = self.add(
            self.shape(score, nw, 768, 256), self.mem(bias.reshape(1, 768, 256))
        )
        if shift:
            if index not in self.masks:
                mask = a.calculate_mask(D, D, dtype=torch.float32)[index]
                self.masks[index] = self.mem(
                    mask.reshape(hb, wb, 256, 256).transpose(0, 1).reshape(nw, 1, 65536)
                )
            score = self.add(self.shape(score, nw, 3, 65536), self.masks[index])
        z = self.mm(self.soft(self.shape(score, nw * 3, 256, 256)), v)
        z = self.tr(self.shape(z, nw, 3, 256 * 30), 2)
        z = self.tr(self.shape(z, 3, nw * 256, 30))
        z = self.tr(self.shape(z, 90, wb, hb * 256), 2)
        z = self.tr(self.shape(z, wb, 90 * D, w), 2)
        return self.roll(self.shape(z, 90, D, D), sh, sw)

    def unit(self, x):
        self.put(torch.ones(1))
        return self.shape(
            self.op(
                "Normalize", self.shape(x, 180, 1, N), "0=1 1=1 2=1e-12 3=1 4=0 9=2"
            ),
            6,
            30,
            N,
        )

    def att(self, x, a):
        # DAT2 alternates spatial and channel attention, swapping the two gate inputs.
        f = self.conv(x, a.qkv)
        q, k, v = parts = [self.crop(f, i * 180, (i + 1) * 180) for i in range(3)]
        spatial_mode = hasattr(a, "attns")
        if spatial_mode:
            shift = (a.rg_idx % 2 == 0 and a.b_idx % 4 == 2) or (
                a.rg_idx % 2 == 1 and a.b_idx % 4 == 0
            )
            t = self.cat([self.spatial(parts, a, i, shift) for i in range(2)])
        else:
            z = self.mul(
                self.mm(self.unit(q), self.tr(self.unit(k))), self.mem(a.temperature)
            )
            t = self.shape(self.mm(self.soft(z), self.shape(v, 6, 30, N)), 180, D, D)
        u = self.seq(v, a.dwconv)
        c = self.op(
            "Sigmoid", self.seq(u if spatial_mode else t, a.channel_interaction)
        )
        s = self.op(
            "Sigmoid", self.seq(t if spatial_mode else u, a.spatial_interaction)
        )
        return self.conv(
            self.add(
                self.mul(t, c if spatial_mode else s),
                self.mul(u, s if spatial_mode else c),
            ),
            a.proj,
        )

    def block(self, x, b):
        x = self.add(x, self.att(self.norm(x, b.norm1), b.attn))
        f = b.ffn
        z = self.op("GELU", self.conv(self.norm(x, b.norm2), f.fc1), "0=0")
        gate = self.conv(self.norm(self.crop(z, 180, 360), f.sg.norm), f.sg.conv)
        return self.add(x, self.conv(self.mul(self.crop(z, 0, 180), gate), f.fc2))

    def v4(self, m, x):
        mean = self.mem(m.mean[0])
        y = self.conv(self.op("BinaryOp", [x, mean], "0=1"), m.conv_first)
        z = self.norm(y, m.before_RG[1])
        for group in m.layers:
            skip = z
            for b in group.blocks:
                z = self.block(z, b)
            z = self.add(skip, self.conv(z, group.conv))
        z = self.add(y, self.conv(self.norm(z, m.norm), m.conv_after_body))
        z = self.seq(self.seq(z, m.conv_before_upsample), m.upsample)
        return self.add(self.conv(z, m.conv_last), mean)
