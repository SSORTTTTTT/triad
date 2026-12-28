// 722 to 726: the lanes' pictures (Source/Stitch/MultiLanesArt.h), all four, with their lines where HOLD and LIFT are
inline void lanes (const juce::File& pictures)
{
    juce::Image im (juce::Image::RGB, 1100, 640, true); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); const auto c = triad::stitch::accent();
    for (int m = 0; m < 4; ++m) for (int k = 0; k < 2; ++k)
    {
        ss::ui::fxart::Live l; l.T = 5.09; l.light = 1.1; for (int i = 0; i < 132; ++i) { const double t = i / 60.0, h = std::fmod (t, 0.5); l.past.push_back ((float) multilanes::heightOf (juce::Decibels::gainToDecibels (0.75 * std::exp (-h / 0.13) + 0.004, -100.0))); } for (int i = 0; i < 4; ++i) l.age[i] = 0.2 + 0.5 * i; l.hits = 4; l.level = l.past.back();
        const juce::Rectangle<float> r (10.0f + 270.0f * (float) k, 8.0f + 78.0f * (float) m, 260.0f, 70.0f); g.setColour (juce::Colour (0xff0a0a0d)); g.fillRoundedRectangle (r, 14.0f); multilanes::Look q; q.mode = m; q.hold = k == 0 ? -19.0 : -10.0; q.lift = k == 0 ? -32.0 : -40.0; multilanes::drawLane (g, r, c, l, q);
        int lit = 0; if (m == multilanes::ott) for (float d : { -1.0f, 0.0f, 1.0f }) lit += im.getPixelAt ((int) (2.0f * r.getX()) + 60, (int) (2.0f * (r.getCentreY() - 35.0f * 0.93f * (float) multilanes::heightOf (q.hold)) + d)).getBrightness() > 0.8f ? 1 : 0; if (m == multilanes::ott) check (lit > 0, "OTT's white line stands where HOLD is");
    }
    if (pictures != juce::File()) { const auto f = pictures.getChildFile ("Small-lanes.png"); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (im, o); } std::cout << "PASS: the Multiband's four pictures in a lane" << std::endl;
}
