# Copyright (C) 2026 JKX
"""Extend a freshly built upstream page with JKX controls."""
from build_retained_screens import Document


def extend(result: dict) -> Document:
    """Bind the upstream builder interface to the page's own mutable tables."""
    doc = Document(result["id"])
    doc.state = result.setdefault("state", {})
    doc.actions = result.setdefault("actions", {})
    doc.events = result.setdefault("events", {})
    doc.bindings = result.setdefault("bindings", [])
    doc.symbols = result.setdefault("symbols", {})
    doc.detail = result.get("detail")
    doc.timelines.items = result["timelines"]
    return doc
