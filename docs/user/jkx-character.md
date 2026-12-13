# Choose Jaden in Jedi Academy

With the converted Academy character assets installed, enter these commands during normal Yavin gameplay.

```text
playerModel jedi_rm head_c1 torso_g1 lower_e1
playerTint 100 180 230
```

Use `playerModel` or `playerTint` alone to inspect the active selection. Enter RGB values from 0 to 255. White restores the original colors. The family supplies the voice. A rejected combination leaves your active character unchanged.

The families are jedi_hm, jedi_hf, jedi_kdm, jedi_rm, jedi_tf and jedi_zf. To restore the starting appearance use `playerModel jedi_tf head_a1 torso_a1 lower_a1` and `playerTint 255 255 255`.

To set defaults before starting a campaign, use g_char_model, g_char_skin_head, g_char_skin_torso, g_char_skin_legs and g_char_color_red, g_char_color_green, g_char_color_blue. Apply these defaults during gameplay with `playerModel player`. Loading a saved character takes precedence over changed defaults. Switch families outside cinematics.
