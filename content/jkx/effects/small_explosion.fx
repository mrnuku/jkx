// Raven Outcast env/small_explode, translated to Q4 BSE.
effect effects/jk2/small_explode
{
	size 160
	spawner "fire" {
		count 6,6
		sprite {
			material "jk2/med_explode/fire"
			blend add
			duration 1.1,1.2
			gravity -0.014,0
			start {
				offset { box -5,-5,-5,5,5,5 }
				velocity { box -3,-3,-3,3,3,3 }
				size { box 1,1,3,3 }
				tint { point 1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 8,8,16,16 } fade { point 1 } }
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
				offset { box -2,-2,-2,2,2,2 }
				velocity { box -6,-10,-10,6,10,10 }
				size { box 3,3,4,4 }
				tint { point 1,1,1 }
				fade { box 0.6,0.8 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 12,12,16,16 } fade { point 0 } }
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
				offset { box -2,-2,-2,2,2,2 }
				velocity { box -100,-80,-80,100,80,80 }
				size { box 0.3,0.3,0.8,0.8 }
				tint { box 0.9608,0.6627,0,1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 0.3,0.3,0.8,0.8 } fade { point 0 } }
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
				offset { box -2,-2,-2,2,2,2 }
				velocity { box -100,-80,-80,100,80,80 }
				size { box 0.3,0.3,0.8,0.8 }
				tint { box 0.9608,0.6627,0,1,1,1 }
				fade { point 1 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 0.3,0.3,0.8,0.8 } fade { point 0 } }
		}
	}
}
