# Copyright (C) 2026 JKX
"""Extend a freshly built upstream page with JKX controls."""
from build_retained_screens import Document
from retained_create_server import text_row as stock_text_row
from retained_mp_menus import match_number_row as stock_number_row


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


def _field(builder, doc, *args, feedback=None, **kwargs):
    # Classic fields use their own focus artwork instead of the Q4 wash.
    first = len(doc.timelines.items)
    row = builder(doc, *args, **kwargs)
    if feedback is not None:
        del doc.timelines.items[first:]
        row["control"]["states"] = feedback
    return row


def text_row(doc, *args, **kwargs):
    return _field(stock_text_row, doc, *args, **kwargs)


def match_number_row(doc, *args, **kwargs):
    return _field(stock_number_row, doc, *args, **kwargs)
