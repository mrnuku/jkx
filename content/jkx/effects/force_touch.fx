// Outcast effects/force_touch.efx. The glow material uses the converted retail whiteGlow.
effect effects/jk2/force_touch {
	size 64
	sound "distraction" { soundShader "jkx/jk2/force/mindtrick" }
	emitter "touch" {
		duration .4,.4
		rate 25,40
		sprite {
			duration .35,.5
			material "jkx/rocket/glow"
			gravity .028,.141
			start {
				offset { box 0,-5,-5,15,5,5 }
				velocity { box 30,-25,-25,50,25,25 }
				acceleration { box 10,-15,-15,20,15,15 }
				size { box .2,.2,.3,.3 }
				tint { box 0,.4,1,.3,1,1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope forceTouchFade } }
			end { size { box .75,.75,1.5,1.5 } fade { point 0 } }
		}
	}
}
