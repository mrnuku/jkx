# Copyright (C) 2026 JKX
"""Use the staged Vulkan client without taking focus or capturing input."""

import os


def actor_session(cfg):
    return ["+set", "in_mouse", "0", "+set", "in_joystick", "0",
            "+set", "r_screen", str(int(os.environ.get("JKX_TEST_SCREEN", "1"))),
            "+set", "r_mode", "-1", "+set", "r_windowWidth", "1280", "+set", "r_windowHeight", "720",
            "+set", "com_showFPS", "1", "+set", "com_showLightCount", "1",
            "+exec", "configs/" + cfg.name]
