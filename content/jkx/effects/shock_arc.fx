effect effects/jk2/shock_arc
{
	size 256
	spawner "contact" {
		count 1,1
		locked
		electricity {
			duration 0.1,0.15
			blend add
			branch grow taper ravenStep 16
			intensity 5.5,5.5
			jitterRate 60
			jitterSize 3,7,7
			material "jk2/force_drain_line"
			start {
				size { point 1.5 }
				length { box 0,0,0,0,0,0 useEndOrigin }
				tint { point 1,1,1 }
			}
			motion { size { envelope linear } tint { envelope linear } }
			end {
				size { point 4 }
				tint { point 0.5,0.5,0.5 }
			}
		}
	}
}
