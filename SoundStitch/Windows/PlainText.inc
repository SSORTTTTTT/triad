    // Sound Stitch: small text without fitting to the pixel grid, as on the Mac (put here by SoundStitch/CMakeLists.txt; kept for as long as the plug-in is loaded)
    static IDWriteRenderingParams3* const plainText = []() -> IDWriteRenderingParams3*
    {
        IDWriteRenderingParams3* made = nullptr; SharedResourcePointer<Direct2DFactories> factories; const auto how = SystemStats::getEnvironmentVariable ("SS_TEXT", "2").getIntValue();
        if (how > 0)
            if (auto f3 = factories->getDWriteFactory().getInterface<IDWriteFactory3>())
                f3->CreateCustomRenderingParams (1.8f, 0.0f, 0.0f, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT, how == 1 ? DWRITE_RENDERING_MODE1_NATURAL_SYMMETRIC : DWRITE_RENDERING_MODE1_OUTLINE, DWRITE_GRID_FIT_MODE_DISABLED, &made);
        return made;
    }();
    if (plainText != nullptr) deviceContext->SetTextRenderingParams (plainText);
