//go:build !dot

package display

import (
	"image"
	"image/color"
	"image/draw"
	"math"
	"strconv"
	"time"

	"golang.org/x/image/font"
)

// Echo Time-inspired analog clockfaces (adapted from bchurch95/echo-time-clock design study):
//   - styleOledDots:      Minimalist Perimeter Dot OLED Analog (pure black + 12 dots + mic-mute arc)
//   - styleCircadian:     Circadian Nightstand Red -> Sunrise Transition Analog
//   - styleImpressionist: Impressionist Painterly Landscape Analog + weather pill

var (
	etBlack      = color.RGBA{0, 0, 0, 255}
	etWhite      = color.RGBA{255, 255, 255, 255}
	etSkyDot     = color.RGBA{91, 155, 213, 255}
	etIceHour    = color.RGBA{191, 216, 246, 255}
	etCobaltSec  = color.RGBA{46, 123, 255, 255}
	etMuteArc    = color.RGBA{230, 30, 60, 255}
	etNightRed   = color.RGBA{201, 54, 54, 255}
	etDawnTop    = color.RGBA{13, 27, 62, 255}
	etDawnMid    = color.RGBA{59, 49, 84, 255}
	etDawnBottom = color.RGBA{212, 116, 50, 255}
	etImpLav     = color.RGBA{184, 168, 216, 255}
	etImpPeach   = color.RGBA{232, 168, 154, 255}
	etImpOchre   = color.RGBA{227, 193, 111, 255}
	etImpCypress = color.RGBA{78, 124, 107, 255}
	etImpCoral   = color.RGBA{232, 93, 74, 255}
	etPillBg     = color.RGBA{28, 31, 36, 220}
)

// --- Shared *paint rendering helpers ---

func (p *paint) fillSolid(b image.Rectangle, c color.RGBA) {
	draw.Draw(p.dst, b.Intersect(p.dst.Bounds()), image.NewUniform(c), image.Point{}, draw.Src)
}

func dialPoint(cx, cy, dist, deg float64) (float64, float64) {
	a := (deg - 90) * math.Pi / 180
	return cx + dist*math.Cos(a), cy + dist*math.Sin(a)
}

// oledDotsDial draws 12 perimeter micro-dots, skeletonized ice-blue hour hand, white minute hand,
// cobalt second hand, and a bottom 120-degree crimson mute arc when muted.
func (p *paint) oledDotsDial(now time.Time, cx, cy, rad float64, muted bool) {
	dotR := max(rad*0.024, 2.2)
	for i := range 12 {
		x, y := dialPoint(cx, cy, rad*0.90, float64(i*30))
		col, dr := etSkyDot, dotR
		if i%3 == 0 {
			col, dr = etWhite, dotR*1.35
		}
		p.fxDisc(x, y, dr, col, 1)
	}
	if muted {
		// Bottom 120-degree crescent arc (120..240 deg clockwise from 12 o'clock).
		arcW := max(rad*0.028, 3.0)
		for deg := 120.0; deg < 240.0; deg += 3.0 {
			x0, y0 := dialPoint(cx, cy, rad*0.97, deg)
			x1, y1 := dialPoint(cx, cy, rad*0.97, deg+3.2)
			p.fxLine(x0, y0, x1, y1, arcW, etMuteArc, 0.95)
		}
	}

	h, m, sec := float64(now.Hour()%12), float64(now.Minute()), float64(now.Second())
	hDeg, mDeg, sDeg := (h+m/60)*30, (m+sec/60)*6, sec*6

	// Skeletonized pale-ice-blue hour hand: outer baton with dark center cutout.
	hx0, hy0 := dialPoint(cx, cy, -rad*0.06, hDeg)
	hx1, hy1 := dialPoint(cx, cy, rad*0.52, hDeg)
	p.fxLine(hx0, hy0, hx1, hy1, max(rad*0.06, 5), etIceHour, 1)
	cx0, cy0 := dialPoint(cx, cy, rad*0.18, hDeg)
	cx1, cy1 := dialPoint(cx, cy, rad*0.44, hDeg)
	p.fxLine(cx0, cy0, cx1, cy1, max(rad*0.022, 2), etBlack, 1)

	// Slender white minute hand.
	mx0, my0 := dialPoint(cx, cy, -rad*0.08, mDeg)
	mx1, my1 := dialPoint(cx, cy, rad*0.78, mDeg)
	p.fxLine(mx0, my0, mx1, my1, max(rad*0.036, 3), etWhite, 1)

	// Hairline cobalt-blue second hand + ringed center hub.
	sx0, sy0 := dialPoint(cx, cy, -rad*0.15, sDeg)
	sx1, sy1 := dialPoint(cx, cy, rad*0.84, sDeg)
	p.fxLine(sx0, sy0, sx1, sy1, max(rad*0.014, 1.8), etCobaltSec, 1)
	p.fxDisc(cx, cy, max(rad*0.048, 4.5), etCobaltSec, 1)
	p.fxDisc(cx, cy, max(rad*0.022, 2.0), etBlack, 1)
}

// circadianDawnFactor returns 0.0 during night (21:00..05:00), ramps 0->1 across 05:00..06:30,
// stays 1.0 during day (06:30..19:30), and ramps 1->0 across 19:30..21:00.
func circadianDawnFactor(now time.Time) float64 {
	mins := float64(now.Hour()*60 + now.Minute())
	switch {
	case mins < 300 || mins >= 1260: // < 05:00 or >= 21:00
		return 0
	case mins < 390: // 05:00 .. 06:30
		return (mins - 300) / 90
	case mins < 1170: // 06:30 .. 19:30
		return 1
	default: // 19:30 .. 21:00
		return 1 - (mins-1170)/90
	}
}

func (p *paint) fillCircadianBg(b image.Rectangle, dawn float64) {
	b = b.Intersect(p.dst.Bounds())
	if dawn <= 0.001 {
		p.fillSolid(b, etBlack)
		return
	}
	top := lerp(etBlack, etDawnTop, dawn)
	mid := lerp(etBlack, etDawnMid, dawn)
	bot := lerp(etBlack, etDawnBottom, dawn)
	dy := float64(max(1, b.Dy()-1))
	for y := b.Min.Y; y < b.Max.Y; y++ {
		t := float64(y-b.Min.Y) / dy
		var c color.RGBA
		if t < 0.55 {
			c = lerp(top, mid, t/0.55)
		} else {
			c = lerp(mid, bot, (t-0.55)/0.45)
		}
		for x := b.Min.X; x < b.Max.X; x++ {
			p.dst.SetRGBA(x, y, c)
		}
	}
}

func (p *paint) circadianDial(now time.Time, cx, cy, rad, dawn float64, numFace font.Face) {
	ink := lerp(etNightRed, etWhite, dawn)
	if numFace != nil {
		ch := numFace.Metrics().CapHeight.Round()
		for i := 1; i <= 12; i++ {
			label := strconv.Itoa(i)
			x, y := dialPoint(cx, cy, rad*0.80, float64(i*30))
			w := p.width(numFace, label)
			p.text(numFace, label, int(x)-w/2, int(y)+ch/2, ink)
		}
	}
	h, m, sec := float64(now.Hour()%12), float64(now.Minute()), float64(now.Second())
	hDeg, mDeg, sDeg := (h+m/60)*30, (m+sec/60)*6, sec*6

	hx0, hy0 := dialPoint(cx, cy, -rad*0.06, hDeg)
	hx1, hy1 := dialPoint(cx, cy, rad*0.48, hDeg)
	p.fxLine(hx0, hy0, hx1, hy1, max(rad*0.055, 4.5), ink, 1)

	mx0, my0 := dialPoint(cx, cy, -rad*0.08, mDeg)
	mx1, my1 := dialPoint(cx, cy, rad*0.74, mDeg)
	p.fxLine(mx0, my0, mx1, my1, max(rad*0.038, 3.2), ink, 1)

	sx0, sy0 := dialPoint(cx, cy, -rad*0.14, sDeg)
	sx1, sy1 := dialPoint(cx, cy, rad*0.82, sDeg)
	p.fxLine(sx0, sy0, sx1, sy1, max(rad*0.014, 1.5), ink, 0.85)
	p.fxDisc(cx, cy, max(rad*0.045, 4), ink, 1)
}

func (p *paint) fillImpressionistBg(b image.Rectangle) {
	b = b.Intersect(p.dst.Bounds())
	dy := float64(max(1, b.Dy()-1))
	dx := float64(max(1, b.Dx()-1))
	for y := b.Min.Y; y < b.Max.Y; y++ {
		ty := float64(y-b.Min.Y) / dy
		rowBase := lerp(etImpLav, etImpPeach, clamp01(ty*1.3))
		if ty > 0.65 {
			rowBase = lerp(etImpPeach, etImpOchre, (ty-0.65)/0.35)
		}
		for x := b.Min.X; x < b.Max.X; x++ {
			tx := float64(x-b.Min.X) / dx
			// Subtle painterly wave modulation across the canvas.
			w := 0.5 + 0.5*math.Sin(tx*9.0+ty*4.0)*math.Cos(ty*7.0-tx*3.0)
			c := lerp(rowBase, etImpOchre, w*0.18)
			p.dst.SetRGBA(x, y, c)
		}
	}
	// Stylized cypress silhouette on the right-lower third, echoing the Monet prompt.
	cx := float64(b.Min.X) + dx*0.76
	topY := float64(b.Min.Y) + dy*0.26
	botY := float64(b.Max.Y)
	for i := range 22 {
		t := float64(i) / 21.0
		y := topY + (botY-topY)*t
		r := (0.015 + 0.045*math.Sin(t*math.Pi*0.85)) * min(dx, dy)
		p.fxDisc(cx+math.Sin(t*6)*4, y, r, etImpCypress, 0.72)
	}
}

func (p *paint) impressionistDial(now time.Time, cx, cy, rad float64, numFace, pillFace font.Face, temp string) bool {
	if numFace != nil {
		ch := numFace.Metrics().CapHeight.Round()
		for _, pair := range []struct {
			n   string
			deg float64
		}{{"12", 0}, {"3", 90}, {"6", 180}, {"9", 270}} {
			x, y := dialPoint(cx, cy, rad*0.78, pair.deg)
			w := p.width(numFace, pair.n)
			// Subtle shadow for legibility over painterly sky.
			p.text(numFace, pair.n, int(x)-w/2+1, int(y)+ch/2+1, color.RGBA{0, 0, 0, 120})
			p.text(numFace, pair.n, int(x)-w/2, int(y)+ch/2, etWhite)
		}
	}

	drewPill := false
	if temp != "" && pillFace != nil {
		px, py := dialPoint(cx, cy, rad*0.52, 235)
		phCh := pillFace.Metrics().CapHeight.Round()
		pw := p.width(pillFace, temp) + p.s(22)
		ph := phCh + p.s(14)
		pr := image.Rect(int(px)-pw/2, int(py)-ph/2, int(px)+pw/2, int(py)+ph/2)
		p.fillSolid(pr, etPillBg)
		p.text(pillFace, temp, pr.Min.X+p.s(11), pr.Min.Y+ph/2+phCh/2, etWhite)
		drewPill = true
	}

	h, m, sec := float64(now.Hour()%12), float64(now.Minute()), float64(now.Second())
	hDeg, mDeg, sDeg := (h+m/60)*30, (m+sec/60)*6, sec*6

	hx0, hy0 := dialPoint(cx, cy, -rad*0.06, hDeg)
	hx1, hy1 := dialPoint(cx, cy, rad*0.50, hDeg)
	p.fxLine(hx0, hy0, hx1, hy1, max(rad*0.045, 3.8), etWhite, 0.96)

	mx0, my0 := dialPoint(cx, cy, -rad*0.08, mDeg)
	mx1, my1 := dialPoint(cx, cy, rad*0.78, mDeg)
	p.fxLine(mx0, my0, mx1, my1, max(rad*0.030, 2.5), etWhite, 0.98)

	sx0, sy0 := dialPoint(cx, cy, -rad*0.14, sDeg)
	sx1, sy1 := dialPoint(cx, cy, rad*0.84, sDeg)
	p.fxLine(sx0, sy0, sx1, sy1, max(rad*0.014, 1.6), etImpCoral, 1)
	p.fxDisc(cx, cy, max(rad*0.040, 3.8), etImpCoral, 1)
	return drewPill
}
