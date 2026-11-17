effect effects/jkx_saber_contact
{
size 64
spawner "contact"
{
count 1,1
sprite
{
duration 0.12,0.12
blend add
material "jkx/saber/contact_glow"
start { size { point 7,7 } fade { point 1 } }
motion { fade { envelope linear } }
end { fade { point 0 } }
}
}
}
