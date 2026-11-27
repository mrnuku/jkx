// Raven Outcast env/med_explode, translated to Q4 BSE.
effect effects/jk2/med_explode
{
	size 320
	spawner "fire" {
		count 6,6
		sprite {
			material "jk2/med_explode/fire"
			blend add
			duration 1.1,1.2
			gravity -0.014,0
			start {
				offset { box -14,-14,-14,14,14,14 }
				velocity { box -3,-3,-3,3,3,3 }
				size { box 6,6,12,12 }
				tint { point 1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 32,32,54,54 } fade { point 1 } }
		}
	}
	spawner "steam" {
		count 5,5
		sprite {
			material "jk2/med_explode/steam"
			blend add
			duration 1.8,2.4
			gravity -0.019,-0.006
			start {
				offset { box -8,-8,-8,8,8,8 }
				velocity { box -6,-10,-10,6,10,10 }
				size { box 4,4,4,4 }
				tint { point 1,1,1 }
				fade { box 0.6,0.8 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 24,24,32,32 } fade { point 0 } }
		}
	}
	spawner "sparks" {
		count 16,20
		sprite {
			material "jk2/med_explode/spark"
			blend add
			duration 0.7,0.9
			gravity 0.11,0.30
			impact { bounce 0.2 }
			start {
				offset { box -8,-8,-8,8,8,8 }
				velocity { box -200,-120,-120,200,120,120 }
				size { box 0.4,0.4,0.9,0.9 }
				tint { box 0.9608,0.6627,0,1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 0.4,0.4,0.9,0.9 } fade { point 0 } }
		}
	}
	spawner "small_sparks" {
		count 6,6
		sprite {
			material "jk2/med_explode/spark"
			blend add
			duration 0.7,0.9
			gravity 0.11,0.23
			impact { bounce 0.2 }
			start {
				offset { box -8,-8,-8,8,8,8 }
				velocity { box -160,-120,-120,160,120,120 }
				size { box 0.3,0.3,1,1 }
				tint { box 0.9608,0.6627,0,1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 0.3,0.3,1,1 } fade { point 0 } }
		}
	}
}
