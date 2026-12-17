//go:build !dot && !spot

package display

import (
	"image"
	"image/color"

	"github.com/HuskerMinion/techo5/echod/internal/lib/locale"
)

// echoTimeDialGeom computes a centered dial center and radius inside box, leaving room for a date
// line below when not in compact corner mode.
func (r *renderer) echoTimeDialGeom(box image.Rectangle) (cx, cy, rad float64, showDate bool) {
	showDate = !r.cornered && box.Dy() > r.s(220)
	availH := box.Dy()
	if showDate {
		availH -= r.s(64)
	}
	rad = float64(min(box.Dx(), availH)) * 0.44
	if rad < 24 {
		rad = 24
	}
	cx = float64(box.Min.X + box.Dx()/2)
	cy = float64(box.Min.Y + availH/2)
	return cx, cy, rad, showDate
}

// oledDotsStyle draws the Minimalist Perimeter Dot OLED Analog face on Show / Sparrow.
func (r *renderer) oledDotsStyle(s scene, box image.Rectangle) {
	if !r.cornered {
		r.fillSolid(r.dst.Bounds(), etBlack)
	}
	cx, cy, rad, showDate := r.echoTimeDialGeom(box)
	r.paint.oledDotsDial(s.now, cx, cy, rad, s.muted)
	if showDate {
		r.echoTimeDateLine(s, box, int(cy+rad)+r.s(44), etSkyDot)
	}
	r.over.note(image.Rect(int(cx-rad), int(cy-rad), int(cx+rad), int(cy+rad)))
}

// circadianStyle draws the Circadian Nightstand Red -> Sunrise Transition Analog face on Show / Sparrow.
func (r *renderer) circadianStyle(s scene, box image.Rectangle) {
	dawn := circadianDawnFactor(s.now)
	if !r.cornered {
		r.fillCircadianBg(r.dst.Bounds(), dawn)
	}
	cx, cy, rad, showDate := r.echoTimeDialGeom(box)
	numFace := r.styleFace(false, max(12, int(rad*0.18*float64(drawnFor)/float64(r.w))))
	r.paint.circadianDial(s.now, cx, cy, rad, dawn, numFace)
	if showDate {
		dateCol := lerp(etNightRed, etIceHour, dawn)
		r.echoTimeDateLine(s, box, int(cy+rad)+r.s(44), dateCol)
	}
	r.over.note(image.Rect(int(cx-rad), int(cy-rad), int(cx+rad), int(cy+rad)))
}

// impressionistStyle draws the Impressionist Painterly Landscape Analog face on Show / Sparrow.
// Returns true when it drew its own weather pill, false if the weather corner should be shown.
func (r *renderer) impressionistStyle(s scene, box image.Rectangle) bool {
	if !r.cornered {
		r.fillImpressionistBg(r.dst.Bounds())
	}
	cx, cy, rad, showDate := r.echoTimeDialGeom(box)
	numFace := r.styleFace(true, max(14, int(rad*0.22*float64(drawnFor)/float64(r.w))))
	pillFace := r.small
	drewWeather := r.paint.impressionistDial(s.now, cx, cy, rad, numFace, pillFace, s.weather.Temp)
	if showDate {
		r.echoTimeDateLine(s, box, int(cy+rad)+r.s(44), etWhite)
	}
	r.over.note(image.Rect(int(cx-rad), int(cy-rad), int(cx+rad), int(cy+rad)))
	return drewWeather && !r.cornered
}

func (r *renderer) echoTimeDateLine(s scene, box image.Rectangle, baseline int, col color.RGBA) {
	df := r.styleFace(false, 28)
	txt := locale.Weekday(s.now, screenLang()) + "  ·  " + locale.MonthDay(s.now, screenLang()) + alarmSuffix(s)
	txt = r.clipTo(df, txt, box.Dx()-r.s(24))
	w := r.width(df, txt)
	x := box.Min.X + (box.Dx()-w)/2
	r.text(df, txt, x, baseline, col)
	r.setDateAt(image.Rect(x, baseline-r.s(28), x+w, baseline+r.s(8)))
}
