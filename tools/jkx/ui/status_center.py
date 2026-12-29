# Copyright (C) 2026 JKX
"""CG_DrawCenterString uses the receiving client's line order and fade."""

from status_chat import message_rows


def document():
    return message_rows("jkx.status_center", centered=True)
