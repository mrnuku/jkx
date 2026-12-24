effect effects/bowcaster_bounce_wall
{
	size 16
	spawner "flash" {
		count 1,1
		oriented {
			ravenQuad
			ravenAlphaCurve 3 50 50
			duration 0.1,0.1
			blend add
			material "jkx/disruptor/death/whiteFlare"
			start {
				tint { point 0.2196,0.8706,0.003922 }
				size { point 8,8 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 1,1 } fade { point 0 } }
		}
	}
}
