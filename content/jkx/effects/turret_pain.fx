// Native BSE counterparts of Outcast spark_exp_nosnd and turret/explode.
effect effects/jk2/turret_pain
{
	size 160
	spawner "flash lines" {
		count 2,4
		line {
			duration 0.1,0.2
			material "jk2/probe_explosion/spark"
			start {
				length { box 12,-10,-10,18,10,10 }
				size { box 0.2,0.5 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 0.2 } fade { point 0 } }
		}
	}
	spawner "flash lines alternate" {
		count 2,4
		line {
			duration 0.1,0.2
			material "jk2/turret/spark2"
			start {
				length { box 12,-10,-10,18,10,10 }
				size { box 0.2,0.5 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 0.2 } fade { point 0 } }
		}
	}
	spawner "sparks" {
		count 8,10
		line {
			duration 0.7,1.1
			material "jk2/probe_explosion/spark"
			generatedLine
			gravity 0.235,0.377
			impact { bounce 0.18 }
			start {
				length { box 8,0,0,12,0,0 }
				velocity { box 120,-140,-140,225,140,140 }
				size { box 0.5,0.75 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 0.5 } fade { point 0 } }
		}
	}
	spawner "blue sparks" {
		count 10,10
		line {
			duration 0.7,1.1
			material "jk2/probe_explosion/sparkblue"
			generatedLine
			gravity 0.235,0.377
			impact { bounce 0.18 }
			start {
				length { box 6,0,0,16,0,0 }
				velocity { box 120,-160,-160,225,160,160 }
				size { box 0.5,0.75 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 0.5 } fade { point 0 } }
		}
	}
	spawner "steam" {
		count 3,4
		sprite {
			duration 0.9,1
			material "jk2/med_explode/steam"
			gravity -0.023,-0.011
			start {
				velocity { box 8,-12,-12,16,12,12 }
				size { point 2,2 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 16,16,32,32 } fade { point 0 } }
		}
	}
}
