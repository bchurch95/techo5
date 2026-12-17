//go:build spot

package display

func (r *roundRenderer) oledDotsFace(s roundScene) {
	r.fillSolid(r.dst.Bounds(), etBlack)
	cx, cy := float64(r.w)/2, float64(r.h)/2
	rad := float64(min(r.w, r.h)) * 0.44
	r.paint.oledDotsDial(s.now, cx, cy, rad, s.muted)
}

func (r *roundRenderer) circadianFace(s roundScene) {
	dawn := circadianDawnFactor(s.now)
	r.fillCircadianBg(r.dst.Bounds(), dawn)
	cx, cy := float64(r.w)/2, float64(r.h)/2
	rad := float64(min(r.w, r.h)) * 0.44
	r.paint.circadianDial(s.now, cx, cy, rad, dawn, r.body)
}

func (r *roundRenderer) impressionistFace(s roundScene) {
	r.fillImpressionistBg(r.dst.Bounds())
	cx, cy := float64(r.w)/2, float64(r.h)/2
	rad := float64(min(r.w, r.h)) * 0.44
	r.paint.impressionistDial(s.now, cx, cy, rad, r.title, r.small, s.weather.Temp)
}
