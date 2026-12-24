effect effects/jk2/shock_arc
{
	size 256
	spawner "contact" {
		count 1,1
		locked
		electricity {
			duration 0.1,0.15
			blend add
			fork 2
			forkMins -5,-8,-8
			forkMaxs 5,8,8
			jitterRate 0.025
			jitterSize 2,5.5,5.5
			material "jk2/force_drain_line"
			start {
				size { point 1.5 }
				length { box 0,0,0,0,0,0 useEndOrigin }
				tint { point 1,1,1 }
			}
			end {
				size { point 4 }
				tint { point 0.5,0.5,0.5 }
			}
		}
	}
}
