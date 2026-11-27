// Native BSE translation of Outcast turret/explode.
effect effects/jk2/turret_explosion
{
	size 640
	light "flash" {
		light {
			duration 0.1,0.1
			material "lights/defaultPointLight"
			start { size { point 412,412,412 } tint { point 1,1,1 } }
			motion { size { envelope linear } }
			end { size { point 100,100,100 } }
		}
	}
	shake "shock" {
		duration 0.5,0.8
		scale 2.5
		attenuateEmitter
		attenuation 0,300
	}
	spawner "lingering smoke" {
		count 8,8
		start 0.2,0.6
		sprite {
			duration 1.5,2
			material "jk2/turret/smoke"
			start {
				offset { box 0,-20,-20,20,20,20 }
				velocity { box 10,-10,-10,30,10,10 }
				size { box 1,1,2,2 }
				tint { box 0.17,0.17,0.17,0.55,0.55,0.55 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 25,25,40,40 } fade { point 0 } }
		}
	}
	spawner "explosion cloud" {
		count 2,2
		sprite {
			duration 0.5,1
			material "jk2/turret/cloud2"
			start {
				offset { box 0,-10,-10,5,10,10 }
				velocity { box 10,-25,-25,35,25,25 }
				size { box 5,5,15,15 }
				tint { point 1,1,1 }
				fade { point 0.3 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 50,50,70,70 } fade { point 0 } }
		}
	}
	spawner "explosion cloud alternate" {
		count 2,2
		sprite {
			duration 0.5,1
			material "jk2/turret/cloud3"
			start {
				offset { box 0,-10,-10,5,10,10 }
				velocity { box 10,-25,-25,35,25,25 }
				size { box 5,5,15,15 }
				tint { point 1,1,1 }
				fade { point 0.3 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 50,50,70,70 } fade { point 0 } }
		}
	}
	spawner "sparks" {
		count 6,10
		line {
			duration 0.3,0.5
			material "jk2/probe_explosion/spark"
			generatedLine
			gravity 0.56,0.66
			impact { bounce 0.18 }
			start {
				offset { box 5,-10,-10,15,10,10 }
				length { box 25,0,0,30,0,0 }
				velocity { box 340,-420,-420,500,420,420 }
				size { box 1,2 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 0.5 } fade { point 0 } }
		}
	}
	spawner "fragments" {
		count 20,20
		sprite {
			duration 1.5,2
			material "jk2/probe_explosion/spark"
			gravity 0.42,0.61
			impact { bounce 0.4 }
			start {
				offset { box 0,-10,-10,10,10,10 }
				velocity { box 250,-450,-450,450,450,450 }
				size { box 0.7,0.7,3.5,3.5 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 0.2,0.2,0.5,0.5 } fade { point 0 } }
		}
	}
	spawner "animated fire" {
		count 4,4
		sprite {
			duration 1.2,1.3
			material "jk2/med_explode/fire"
			start {
				offset { box 0,-10,-10,15,10,10 }
				velocity { box 0,-15,-15,5,15,15 }
				size { box 5,5,10,10 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 25,25,45,45 } fade { point 0 } }
		}
	}
	spawner "animated fire alternate" {
		count 4,4
		sprite {
			duration 1.2,1.3
			material "jk2/turret/rocket"
			start {
				offset { box 0,-10,-10,15,10,10 }
				velocity { box 0,-15,-15,5,15,15 }
				size { box 5,5,10,10 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 25,25,45,45 } fade { point 0 } }
		}
	}
}
