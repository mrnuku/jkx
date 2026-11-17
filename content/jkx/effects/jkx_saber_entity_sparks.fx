effect effects/jkx_saber_entity_sparks
{
	size 32

	spawner "streaks"
	{
		count 7,11
		line
		{
			generatedLine
			duration 0.18,0.32
			gravity 0.18,0.32
			blend add
			material "jkx/saber/spark_filament"
			start
			{
				offset { point 0.75,0,0 }
				velocity { box 85,-140,-140,190,140,140 }
				length { box 7,0,0,27,0,0 }
				size { box 0.25,0.47 }
				tint { box 1,0.68,0.39,1,0.99,0.89 }
				fade { box 0.70,1 }
			}
			motion
			{
				length { envelope linear }
				fade { envelope linear }
			}
			end
			{
				length { point 1,0,0 }
				fade { point 0 }
			}
		}
	}

	spawner "embers"
	{
		count 40,60
		line
		{
			generatedLine
			duration 0.26,0.42
			gravity 0.20,0.30
			blend add
			material "jkx/saber/spark_filament"
			start
			{
				offset { point 0.75,0,0 }
				velocity { box 45,-130,-130,155,130,130 }
				length { box 0.9,0,0,2.8,0,0 }
				size { box 0.16,0.28 }
				tint { box 1,0.58,0.30,1,0.97,0.83 }
				fade { point 1 }
			}
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}
}
