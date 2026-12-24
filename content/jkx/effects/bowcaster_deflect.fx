// Bowcaster deflections reuse the imported gfx/misc/spark and gfx/misc/steam images.
// The native particle template has one restitution coefficient per spawner.
effect effects/bowcaster_deflect
{
	size 384
	spawner "green_tails" {
		count 8,8
		line {
			trailingLine
			ravenTail
			ravenLengthCurve 5 30 40
			duration 0.7,1.1
			gravity 0.33,0.42
			impact { bounce 0.325 }
			blend add
			material "jk2/med_explode/spark"
			start {
				tint { line 0,0.9922,0,0.7059,0.9961,0.6627 }
				velocity { box 120,-80,-80,250,80,80 }
				length { line 8,0,0,16,0,0 }
				size { box 0.3,0.4 }
			}
			motion { length { envelope linear } }
			end { length { line 0.1,0,0,1,0,0 } }
		}
	}
	spawner "steam" {
		count 4,6
		sprite {
			duration 0.9,1
			gravity -0.023,-0.011
			blend add
			material "jk2/med_explode/steam"
			start {
				rotate { box 0,1 }
				velocity { box 8,-12,-12,16,12,12 }
				size { line 4,4,5,5 }
				fade { box 0.2,0.4 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { line 12,12,24,24 } fade { point 0 } }
		}
	}
}
