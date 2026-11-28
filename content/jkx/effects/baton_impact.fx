// Outcast stunBaton/flesh_impact.
effect effects/jk2/baton_impact {
	size 24
	shake "contact" {
		duration 0.125,0.125
		scale 3.2
		attenuateEmitter
		attenuation 0,70
	}
	spawner "flash" {
		count 1,2
		sprite {
			duration 0.3,0.3
			material "jkx/charge/demp2"
			start { size { box 3,3,4.5,4.5 } tint { point .6,.6,1 } fade { point 1 } rotate { box 0,1 }  }
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 6,6,8,8 } fade { point 0 } }
		}
	}
	spawner "scatter" {
		count 1,2
		sprite {
			duration .15,.3
			material "jkx/charge/demp2"
			start { size { box 2,2,2,2 } tint { point .6,.6,1 } fade { point 1 } rotate { box 0,1 } offset { box 0,-5,-5,0,5,5 } }
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 4,4,5,5 } fade { point 0 } }
		}
	}
	spawner "halo" {
		count 1,1
		sprite {
			duration .3,.3
			material "jkx/charge/demp2"
			start { size { box 4,4,6,6 } tint { point .7,.7,1 } fade { point 1 } rotate { box 0,1 }  }
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 10,10,12,12 } fade { point 0 } }
		}
	}
}
