// Native BSE translation of Outcast effects/probeexplosion1.efx.
effect effects/jk2/probe_explosion
{
	size 640
	light "flash" {
		light {
			duration 0.15,0.15
			material "lights/defaultPointLight"
			start { size { point 512,512,512 } tint { point 1,1,1 } }
		}
	}
	shake "shock" {
		duration 0.5,0.8
		scale 3
		attenuateEmitter
		attenuation 0,250
	}
	spawner "fire" {
		count 3,3
		start 0,0.15
		sprite {
			duration 2.8,2.9
			material "jk2/probe_explosion/fire"
			gravity -0.019,0
			start {
				offset { box -40,-10,-10,0,10,10 }
				velocity { box 5,-5,-5,10,5,5 }
				size { box 15,15,30,30 }
				tint { point 1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion {
				size { envelope linear }
				fade { envelope linear }
			}
			end {
				size { box 70,70,85,85 }
				fade { point 0 }
			}
		}
	}
	spawner "fire front" {
		count 5,5
		start 0,0
		sprite {
			duration 2.7,2.9
			material "jk2/probe_explosion/fire"
			gravity -0.019,0
			start {
				offset { box 0,-25,-25,30,25,25 }
				velocity { box 5,-5,-5,10,5,5 }
				size { box 15,15,25,25 }
				tint { point 1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion {
				size { envelope linear }
				fade { envelope linear }
			}
			end {
				size { box 70,70,85,85 }
				fade { point 0 }
			}
		}
	}
	spawner "smoke" {
		count 4,4
		start 0,0.8
		sprite {
			duration 2,3
			material "jk2/probe_explosion/smoke"
			gravity -0.019,0
			start {
				offset { box 0,-25,-25,20,25,25 }
				velocity { box 0,0,0,10,30,20 }
				size { box 3,3,4,4 }
				tint { point 0.549,0.549,0.549 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion {
				size { envelope linear }
				fade { envelope linear }
			}
			end {
				size { box 40,40,60,60 }
				fade { point 0 }
			}
		}
	}
	spawner "dust" {
		count 4,4
		start 0.25,0.5
		sprite {
			duration 1.2,1.2
			material "jk2/probe_explosion/dust"
			gravity 0.047,0.113
			start {
				offset { box -40,-15,-15,15,15,15 }
				velocity { box 20,-20,-20,40,20,20 }
				size { box 1,1,6,6 }
				tint { point 0.8667,0.8196,0.5686 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion {
				size { envelope linear }
				fade { envelope linear }
			}
			end {
				size { box 45,45,55,55 }
				fade { point 0 }
			}
		}
	}
	spawner "flare" {
		count 2,2
		start 0,0
		sprite {
			duration 0.5,0.5
			material "jk2/probe_explosion/flare"
			gravity 0,0
			start {
				offset { box 0,0,0,0,0,0 }
				velocity { box 0,0,0,0,0,0 }
				size { box 40,40,40,40 }
				tint { point 0.9569,0.8235,0.5098 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion {
				size { envelope linear }
				fade { envelope linear }
			}
			end {
				size { box 160,160,170,170 }
				fade { point 0 }
			}
		}
	}
	spawner "spark" {
		count 40,40
		start 0,0
		line {
			duration 0.5,1.2
			material "jk2/probe_explosion/spark"
			generatedNormal
			generatedLine
			gravity 0.235,0.423
			start {
				position { sphere -15,-15,-10,15,15,10 surface }
				velocity { box 400,0,0,600,0,0 }
				length { box 10,0,0,64,0,0 }
				size { box 0.6,1 }
				tint { box 0.9216,0.5412,0.2863,0.9569,0.8235,0.5098 }
			}
			motion {
				length { envelope linear }
			}
			end {
				length { point 0,0,0 }
			}
		}
	}
	spawner "sparkblue" {
		count 6,8
		start 0,0
		line {
			duration 0.8,1
			material "jk2/probe_explosion/sparkblue"
			generatedNormal
			generatedLine
			gravity 0.282,0.47
			start {
				position { sphere -15,-15,-10,15,15,10 surface }
				velocity { box 300,0,0,400,0,0 }
				length { box 32,0,0,48,0,0 }
				size { box 0,1 }
				tint { point 1,1,1 }
			}
			motion {
				length { envelope linear }
			}
			end {
				length { point 0,0,0 }
			}
		}
	}
	spawner "fragments 1" {
		count 4,4
		start 0,0
		sprite {
			duration 2,2.3
			material "jk2/probe_explosion/chunk1"
			generatedNormal
			gravity 0.376,0.47
			start {
				position { sphere -16,-16,-10,16,16,10 surface }
				velocity { box 200,0,0,350,0,0 }
				size { box 9,9,10,10 }
				rotate { box 0,1 }
				fade { point 1 }
			}
			motion {
				rotate { envelope linear }
				fade { envelope linear }
			}
			end {
				rotate { box -0.34,0.34 relative }
				fade { point 0 }
			}
		}
	}
	spawner "fragments 2" {
		count 4,4
		start 0,0
		sprite {
			duration 2,2.3
			material "jk2/probe_explosion/chunk2"
			generatedNormal
			gravity 0.376,0.47
			start {
				position { sphere -16,-16,-10,16,16,10 surface }
				velocity { box 200,0,0,350,0,0 }
				size { box 9,9,10,10 }
				rotate { box 0,1 }
				fade { point 1 }
			}
			motion {
				rotate { envelope linear }
				fade { envelope linear }
			}
			end {
				rotate { box -0.34,0.34 relative }
				fade { point 0 }
			}
		}
	}
	spawner "fragments 3" {
		count 4,4
		start 0,0
		sprite {
			duration 2,2.3
			material "jk2/probe_explosion/chunk3"
			generatedNormal
			gravity 0.376,0.47
			start {
				position { sphere -16,-16,-10,16,16,10 surface }
				velocity { box 200,0,0,350,0,0 }
				size { box 9,9,10,10 }
				rotate { box 0,1 }
				fade { point 1 }
			}
			motion {
				rotate { envelope linear }
				fade { envelope linear }
			}
			end {
				rotate { box -0.34,0.34 relative }
				fade { point 0 }
			}
		}
	}
	effect "leg 1" {
		effect "effects/jk2/probe_bigleg"
		effect "effects/jk2/probe_smleg"
	}
	effect "leg 2" {
		effect "effects/jk2/probe_bigleg"
		effect "effects/jk2/probe_smleg"
	}
}

effect effects/jk2/probe_bigleg
{
	size 640
	spawner "bigleg" {
		count 1,1
		start 0,0
		model {
			duration 5,6
			material "textures/jk2/probe_droid_bigleg_md3_0/material"
			model "models/jk2/probe_droid_bigleg.lwo"
			gravity 0.47,0.564
			impact { bounce 0.15 }
			start {
				offset { box -10,0,0,10,0,0 }
				velocity { box -60,-200,-200,60,200,200 }
				size { point 1,1,1 }
				rotate { box 0,0,0,1,1,1 }
			}
			motion {
				rotate { envelope linear }
			}
			end {
				rotate { box -1.5,-1.5,0,1.5,1.5,0 relative }
			}
		}
	}
}

effect effects/jk2/probe_smleg
{
	size 640
	spawner "smleg" {
		count 1,1
		start 0,0
		model {
			duration 5,6
			material "textures/jk2/probe_droid_smleg_md3_0/material"
			model "models/jk2/probe_droid_smleg.lwo"
			gravity 0.47,0.564
			impact { bounce 0.15 }
			start {
				offset { box -10,0,0,10,0,0 }
				velocity { box -60,-200,-200,60,200,200 }
				size { point 1,1,1 }
				rotate { box 0,0,0,1,1,1 }
			}
			motion {
				rotate { envelope linear }
			}
			end {
				rotate { box -1.5,-1.5,0,1.5,1.5,0 relative }
			}
		}
	}
}
