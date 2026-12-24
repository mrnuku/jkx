// FX_BryarAltHitWall. Outcast arena alone has a 16-unit near cutoff.
effect effects/bryar_wall_impact3
{
	size 192
	spawner "flash_lines" {
		count 8,10
		line {
			duration 0.15,0.2
			blend add
			material "jkx/saber/spark_filament"
			start {
				length { box 12,-10,-10,18,10,10 }
				size { box 0.25,0.5 }
				fade { box 0.45,1 }
			}
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}
	spawner "wall_flash" {
		count 1,1
		oriented {
			ravenQuad
			duration 0.75,0.75
			blend add
			material "jkx/disruptor/death/whiteFlare"
			start {
				size { point 6,6 }
				tint { point 1,0.8,0 }
				fade { point 1 }
			}
			motion { tint { envelope linear } fade { envelope linear } }
			end { tint { point 1,0,0 } fade { point 0 } }
		}
	}
	spawner "flying_streaks"
	{
		count 12,18
		line
		{
			ravenTail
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
		count 12,16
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
