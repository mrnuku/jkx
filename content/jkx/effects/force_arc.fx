// Native electricity forks for Outcast's force/lightning and force/lightningwide.
effect effects/jk2/force_arc
{
	size 2100
	spawner "bolt" {
		count 1,1
		locked
		electricity {
			duration 0.065,0.08
			blend add
			fork 4
			forkMins -12,-32,-20
			forkMaxs 12,32,20
			jitterRate 0.025
			jitterSize 2,6,6
			material "gfx/effects/electricity/electric_blue"
			start {
				size { box 2.5,4 }
				length { box 0,0,0,0,0,0 useEndOrigin }
				tint { point 0.75,0.85,1 }
			}
			end { size { point 1 } }
		}
	}
}
