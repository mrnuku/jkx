effect effects/saber_flesh_smoke
{
	size 32
	spawner "flesh_smoke"
	{
		count 4,5
		sprite
		{
			duration 0.8,1.2
			gravity -0.08,-0.20
			material "jkx/saber/flesh_smoke"
			start
			{
				offset { box 2,-3,-3,2,3,3 }
				velocity { box 15,-12,-12,20,12,12 }
				size { box 2,2,6,6 }
				tint { point 1,1,1 }
				fade { point 1 }
			}
			motion
			{
				size { envelope linear }
				tint { envelope linear }
				fade { envelope linear }
			}
			end
			{
				size { box 6,6,10,10 }
				tint { point 0,0,0 }
				fade { point 0 }
			}
		}
	}
}
