effect effects/jkx_repeater_wall_spark
{
	size 8
	spawner "contact"
	{
		count 1,2
		sprite
		{
			duration 0.30,0.40
			blend add
			material "jkx/impact/spark"
			start
			{
				offset { point 0.5,0,0 }
				size { box 2,2,4,4 }
				tint { point 1,0.82,0.45 }
				fade { point 1 }
			}
			motion
			{
				size { envelope linear }
				fade { envelope linear }
			}
			end
			{
				size { point 12,12 }
				fade { point 0 }
			}
		}
	}
}
