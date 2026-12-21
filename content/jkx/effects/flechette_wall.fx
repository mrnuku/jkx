// Raven flechette/wall_impact. The two glow layers share the 2-3 sprite budget.
effect effects/flechette_wall
{
	size 96
	spawner "glow" {
		count 1,2
		sprite {
			material "jkx/flechette/glow"
			blend add
			duration 0.8,1.4
			start {
				size { line 2,2,6,6 }
				rotate { box 0,1 }
				tint { box 0.9,0.3,0.1,1,0.8,0.3 }
				fade { point 1 }
			}
			motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }
			end { size { point 0,0 } tint { point 0.1,0.1,0.1 } fade { point 0 } }
		}
	}
	spawner "flare" {
		count 1,1
		sprite {
			material "jkx/repeater/flare"
			blend add
			duration 0.8,1.4
			start {
				size { line 2,2,6,6 }
				rotate { box 0,1 }
				tint { box 0.9,0.3,0.1,1,0.8,0.3 }
				fade { point 1 }
			}
			motion { size { envelope linear } tint { envelope linear } fade { envelope linear } }
			end { size { point 0,0 } tint { point 0.1,0.1,0.1 } fade { point 0 } }
		}
	}
	spawner "steam" {
		count 4,4
		start 0,0.1
		attenuation 0,250
		sprite {
			material "jk2/med_explode/steam"
			blend add
			duration 0.6,0.8
			gravity -0.0375,-0.014
			start {
				velocity { box 5,-3,-3,55,3,3 }
				size { line 2,2,3,3 }
				fade { point 0.1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 6,6 } fade { point 0 } }
		}
	}
}
