effect effects/blaster_deflect
{
	size 192
	spawner "flash_lines" {
		count 4,8
		line {
			generatedLine
			duration 0.1,0.2
			blend add
			material "jkx/saber/spark_filament"
			start {
				length { box 12,-10,-10,18,10,10 }
				size { box 0.2,0.5 }
				fade { box 0.25,1 }
			}
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}
	spawner "spark_tails" {
		count 8,20
		line {
			ravenTail
			impact { bounce 0.325 }
			duration 0.7,1.1
			gravity 0.33,0.42
			blend add
			material "jkx/saber/spark_filament"
			start {
				velocity { box 120,-80,-80,250,80,80 }
				length { box 4,0,0,10,0,0 }
				size { box 0.3,0.4 }
			}
			motion { length { envelope linear } }
			end { length { box 0.1,0,0,1,0,0 } }
		}
	}
	spawner "steam" {
		count 4,6
		sprite {
			duration 0.9,1
			gravity -0.023,-0.011
			material "jkx/saber/flesh_smoke"
			start {
				velocity { box 8,-12,-12,16,12,12 }
				size { box 4,4,12,12 }
				fade { box 0.2,0.4 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 12,12,24,24 } fade { point 0 } }
		}
	}
}
