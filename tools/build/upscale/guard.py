# Copyright (C) 2026 JKX
"""Bound private commit for this Windows x64 process and child exporters."""

import ctypes as c
import sys

size = c.c_size_t


class Basic(c.Structure):
    _fields_ = [
        ("per", c.c_int64),
        ("job", c.c_int64),
        ("flags", c.c_uint32),
        ("minws", size),
        ("maxws", size),
        ("active", c.c_uint32),
        ("affinity", size),
        ("priority", c.c_uint32),
        ("sched", c.c_uint32),
    ]


class Limits(c.Structure):
    _fields_ = [
        ("basic", Basic),
        ("io", c.c_uint64 * 6),
        ("process", size),
        ("job", size),
        ("peak", size),
        ("jobpeak", size),
    ]


def check(ok):
    if not ok:
        raise c.WinError(c.get_last_error())


def limit_memory():
    """Install a process-lifetime job and return a peak usage reporter."""
    size_bytes = c.sizeof(Limits)
    if size_bytes != 144:
        sys.exit("Requires x64 Python")
    kernel = c.WinDLL("kernel32", use_last_error=True)
    kernel.CreateJobObjectW.restype = c.c_void_p
    job = c.c_void_p(kernel.CreateJobObjectW(None, None))
    check(job.value)
    limits = Limits()
    # JOB_OBJECT_LIMIT_PROCESS_MEMORY | JOB_OBJECT_LIMIT_JOB_MEMORY
    limits.basic.flags = 0x100 | 0x200
    limits.process = limits.job = 6 * 1024**3
    extended_limit_info = 9
    check(
        kernel.SetInformationJobObject(
            job, extended_limit_info, c.byref(limits), size_bytes
        )
    )
    check(kernel.AssignProcessToJobObject(job, c.c_void_p(-1)))

    def report():
        check(
            kernel.QueryInformationJobObject(
                job, extended_limit_info, c.byref(limits), size_bytes, None
            )
        )
        print(
            f"Private commit limit {limits.process / 2**30:.2f} GiB, peak {limits.jobpeak / 2**20:.1f} MiB"
        )

    return report
