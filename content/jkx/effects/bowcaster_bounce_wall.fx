effect effects/bowcaster_bounce_wall
{
	size 16
	spawner "flash" {
		count 1,1
		oriented {
			duration 0.1,0.1
			blend add
			material "jkx/bowcaster/flare"
			start {
				tint { point 0.2196,0.8706,0.003922 }
				size { point 8,8 }
				fade { point 1 }
			}
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}
}
