// Academy noghri_stick/gas_cloud. One native burst per scheduled cloud pulse.
effect effects/jk3/noghri_cloud {
	size 100
	spawner "gas" {
		count 3,4
		sprite {
			duration 1.6,2
			material "jk3/noghri/cloud"
			start {
				offset { box -10,-10,-10,10,10,10 }
				velocity { box -20,-20,-20,20,20,20 }
				size { box 7,7,8,8 }
				tint { box 0,.349,.08627,0,.6078,.1529 }
				fade { box .4,.5 }
				rotate { box 0,1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 23,23,25,25 } fade { point 0 } }
		}
	}
	spawner "motes" {
		count 6,9
		sprite {
			duration 1.4,1.8
			material "jkx/impact/spark"
			start {
				velocity { box -20,-20,-20,20,20,20 }
				size { box 4,4,5,5 }
				tint { box 0,1,0,1,1,.251 }
				fade { box .3,.5 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { box 12,12,20,20 } fade { point 0 } }
		}
	}
}

effect effects/jk3/noghri_flash {
	size 150
	spawner "flash" {
		count 1,1
		sprite {
			duration .03,.03
			material "jkx/impact/spark"
			start { offset { point 8,0,0 } size { box 5,5,10,10 } tint { point 0,.8,.2 } fade { point .9 } }
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}
}

effect effects/jk3/noghri_hit {
	size 100
	spawner "scatter" {
		count 10,15
		sprite {
			duration .3,.3
			material "jkx/impact/spark"
			start {
				velocity { box -100,-100,-100,100,100,100 }
				size { point 5,5 }
				tint { point 0,.8,.2 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 0,0 } fade { point 0 } }
		}
	}
}

effect effects/jk3/tusken_flash {
	size 150
	spawner "flash" {
		count 1,1
		sprite {
			duration .03,.03
			material "jkx/impact/spark"
			start { offset { point 8,0,0 } size { box 5,5,10,10 } tint { point 1,.6,.1 } fade { point .9 } }
			motion { fade { envelope linear } }
			end { fade { point 0 } }
		}
	}
}

effect effects/jk3/tusken_hit {
	size 100
	spawner "scatter" {
		count 10,15
		sprite {
			duration .3,.3
			material "jkx/impact/spark"
			start {
				velocity { box -100,-100,-100,100,100,100 }
				size { point 5,5 }
				tint { point 1,.6,.1 }
				fade { point 1 }
			}
			motion { size { envelope linear } fade { envelope linear } }
			end { size { point 0,0 } fade { point 0 } }
		}
	}
}
