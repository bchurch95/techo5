//go:build !dot && !spot

package display

import (
	"image"
	"testing"
	"time"

	"github.com/HuskerMinion/techo5/echod/internal/feature/home"
)

func TestCircadianDawnFactor(t *testing.T) {
	cases := []struct {
		hour, min int
		want      float64
	}{
		{2, 0, 0},
		{5, 0, 0},
		{5, 45, 0.5},
		{6, 30, 1},
		{12, 0, 1},
		{20, 15, 0.5},
		{21, 0, 0},
		{23, 30, 0},
	}
	for _, tc := range cases {
		at := time.Date(2026, 12, 16, tc.hour, tc.min, 0, 0, time.UTC)
		got := circadianDawnFactor(at)
		if got < tc.want-0.01 || got > tc.want+0.01 {
			t.Errorf("circadianDawnFactor(%02d:%02d) = %v, want %v", tc.hour, tc.min, got, tc.want)
		}
	}
}

func TestEchoTimeClockStylesRenderSparrow(t *testing.T) {
	r := newRenderer(image.NewRGBA(image.Rect(0, 0, 480, 800)))
	for _, style := range []string{styleOledDots, styleCircadian, styleImpressionist} {
		if err := setStyleForTest(t, style); err != nil {
			t.Fatalf("setStyleForTest(%q): %v", style, err)
		}
		for _, muted := range []bool{false, true} {
			s := scene{
				now:     time.Date(2026, 12, 16, 10, 10, 30, 0, time.UTC),
				phase:   "idle",
				muted:   muted,
				weather: home.Weather{Condition: "partlycloudy", Temp: "48°"},
				style:   styleFactsFor(style, time.Now()),
			}
			r.styledClock(s, style)
			if r.dst.Bounds() != image.Rect(0, 0, 480, 800) {
				t.Fatalf("unexpected dst bounds for %s: %v", style, r.dst.Bounds())
			}
		}
	}
}
