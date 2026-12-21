// Raven rocket/explosion, with the projectile owning its hit_wall audio.
effect effects/rocket_wall
{
	size 512
	decal "burn" {
		decal {
			material "jkx/impact/burn"
			start { size { line 20,20,30,30 } }
		}
	}
	spawner "rocket fire" {
		count 5,5
		start 0,0.2
		sprite {
			material "jk2/turret/rocket"
			blend add
			duration 1.3,1.3
			start {
				offset { box 4,-30,-30,20,30,30 }
				velocity { box 5,-10,-10,10,10,10 }
				rotate { box 0,1 }
				size { line 2,2,8,8 }
			}
			motion { size { envelope linear } }
			end { size { line 35,35,60,60 } }
		}
	}
	spawner "fire" {
		count 3,3
		start 0,0.2
		sprite {
			material "jk2/med_explode/fire"
			blend add
			duration 1.3,1.3
			start {
				offset { box 4,-30,-30,20,30,30 }
				velocity { box 5,-10,-10,10,10,10 }
				rotate { box 0,1 }
				size { line 2,2,8,8 }
			}
			motion { size { envelope linear } }
			end { size { line 35,35,60,60 } }
		}
	}
	spawner "lingering smoke" {
		count 4,4
		start 0.3,0.3
		attenuation 0,1200
		sprite {
			material "jk2/med_explode/steam"
			blend add
			duration 1.5,2.5
			gravity -0.0234,-0.0028
			start {
				offset { box 0,-25,-25,20,25,25 }
				velocity { box 0,-20,-20,10,20,20 }
				acceleration { box -4,-8,-8,4,8,8 }
				rotate { box 0,1 }
				tint { line 0.9882,0.9098,0.7882,1,1,0.8078 }
				size { line 5,5,10,10 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { line 35,35,55,55 } fade { point 0 } }
		}
	}
	spawner "dust" {
		count 3,3
		start 0.25,0.5
		attenuation 0,1000
		sprite {
			material "jk2/probe_explosion/dust"
			duration 0.9,1.4
			gravity 0.028,0.047
			start {
				offset { box 5,-25,-25,15,25,25 }
				velocity { box 20,-20,-20,40,20,20 }
				acceleration { box -5,-5,-5,5,5,5 }
				rotate { box -0.5,0.5 }
				tint { box 0.9451,0.4078,0.01176,1,1,0.4353 }
				size { line 1,1,6,6 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { line 30,30,50,50 } fade { point 0 } }
		}
	}
	light "flash" {
		light {
			duration 0.95,0.95
			material "lights/defaultPointLight"
			start { size { point 350,350,350 } }
			motion { size { envelope linear } }
			end { size { point 100,100,100 } }
		}
	}
	shake "shock" {
		duration 0.5,0.8
		scale 1.5
		attenuateEmitter
		attenuation 0,350
	}
}
