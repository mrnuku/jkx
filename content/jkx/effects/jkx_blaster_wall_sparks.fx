effect effects/jkx_blaster_wall_sparks
{
	size 32

	// These are full-charge counts. Normal shots use half the particle budget.
	spawner "streaks"
	{
		count 8,16
		attenuateEmitter
		line
		{
			duration 0.10,0.20
			blend add
			material "jkx/impact/spark"
			start
			{
				offset { point 0.5,0,0 }
				length { box 15,-15,-15,27,15,15 }
				size { box 0.28,0.65 }
				tint { box 1,0.55,0.20,1,0.95,0.65 }
				fade { box 0.4,1 }
			}
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}

	spawner "flying_streaks"
	{
		count 12,18
		attenuateEmitter
		line
		{
			generatedLine
			duration 0.20,0.34
			gravity 0.16,0.27
			blend add
			material "jkx/impact/spark"
			start
			{
				offset { point 0.5,0,0 }
				velocity { box 85,-150,-150,190,150,150 }
				length { box 8,0,0,29,0,0 }
				size { box 0.22,0.52 }
				tint { box 1,0.52,0.15,1,0.98,0.80 }
				fade { box 0.65,1 }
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
		count 24,36
		attenuateEmitter
		sprite
		{
			duration 0.24,0.42
			gravity 0.15,0.30
			blend add
			material "jkx/impact/spark"
			start
			{
				offset { point 0.5,0,0 }
				velocity { box 55,-165,-165,160,165,165 }
				size { box 0.45,0.45,1.1,1.1 }
				tint { box 1,0.45,0.12,1,0.85,0.50 }
				fade { point 1 }
			}
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}
}
