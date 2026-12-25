R"jk2_pit2(
// jk2/pit -> jk2/pit2. Name alone removes an entity, classname adds one.
{
"name" "worldspawn"
"player" "player_pit2"
}
{
"name" "q3_start_6"
"target" "pit2_spawn_shield"
"target2" "pit2_boss_meter"
}
{
"name" "q3_light_4"
}
{
"name" "q3_light_9"
}
{
"name" "q3_light_7"
"origin" "376 -1384 416"
"_color" "1 1 1"
"light_radius" "307.542 315.542 531.542"
}
{
"name" "q3_light_8"
"origin" "968 -1384 416"
"_color" "1 1 1"
"light_radius" "307.542 315.542 531.542"
}
{
"name" "q3_light_10"
"origin" "376 -792 416"
"_color" "1 1 1"
"light_radius" "307.542 315.542 531.542"
}
{
"name" "q3_light_11"
"origin" "968 -792 416"
"_color" "1 1 1"
"light_radius" "307.542 315.542 531.542"
}
{
"classname" "target_give"
"name" "pit2_spawn_shield"
"origin" "312 -1080 216"
"onSpawn" "0"
"item1" "shield_large"
"item2" "shield_large"
}
{
"classname" "target_bossBattle"
"name" "pit2_boss_meter"
"target" "tavion"
"origin" "328 -1080 216"
}
{
"classname" "light"
"name" "pit2_light_1"
"q3_source_entity" "11"
"q3_light_style" "0"
"origin" "672 -1088 624"
"_color" "1 1 1"
"light_radius" "603.542 611.542 739.542"
}
)jk2_pit2"
