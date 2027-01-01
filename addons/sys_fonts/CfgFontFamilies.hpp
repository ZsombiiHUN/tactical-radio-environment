class CfgFontFamilies {
    class PixelSplitterBold {
        fonts[] = { QPATHTOF(PixelSplitterBold\PixelSplitterBold6),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold7),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold8),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold9),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold10),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold11),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold12),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold13),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold14),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold15),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold16),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold17),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold18),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold19),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold20),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold21),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold22),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold23),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold24),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold25),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold26),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold27),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold28),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold29),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold30),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold31),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold34),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold35),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold37),
                    QPATHTOF(PixelSplitterBold\PixelSplitterBold46)
                };
        spaceWidth = 0.5;
        spacing = 0.065;
    };
    // AN/PRC-163 display, drawn pixel by pixel like the letters of the real one. Letters that are not drawn (lower case,
    // accents, Cyrillic) come from Terminus 4.49.3 (SIL OFL 1.1, see TRE_LCD\OFL.txt).
    // Written by extras/models/prc163/lcd_game.py. Monospaced: spaceWidth is half the height.
    class TRE_LCD {
        fonts[] = {
                    QPATHTOF(TRE_LCD\TRE_LCD12),
                    QPATHTOF(TRE_LCD\TRE_LCD14),
                    QPATHTOF(TRE_LCD\TRE_LCD16),
                    QPATHTOF(TRE_LCD\TRE_LCD18),
                    QPATHTOF(TRE_LCD\TRE_LCD20),
                    QPATHTOF(TRE_LCD\TRE_LCD22),
                    QPATHTOF(TRE_LCD\TRE_LCD24),
                    QPATHTOF(TRE_LCD\TRE_LCD26),
                    QPATHTOF(TRE_LCD\TRE_LCD28),
                    QPATHTOF(TRE_LCD\TRE_LCD30),
                    QPATHTOF(TRE_LCD\TRE_LCD32),
                    QPATHTOF(TRE_LCD\TRE_LCD34),
                    QPATHTOF(TRE_LCD\TRE_LCD36),
                    QPATHTOF(TRE_LCD\TRE_LCD38),
                    QPATHTOF(TRE_LCD\TRE_LCD40),
                    QPATHTOF(TRE_LCD\TRE_LCD42),
                    QPATHTOF(TRE_LCD\TRE_LCD44)
                };
        spaceWidth = 0.5;
        spacing = 0;
    };
    // The same for the large text
    class TRE_LCDL {
        fonts[] = {
                    QPATHTOF(TRE_LCD\TRE_LCDL18),
                    QPATHTOF(TRE_LCD\TRE_LCDL20),
                    QPATHTOF(TRE_LCD\TRE_LCDL22),
                    QPATHTOF(TRE_LCD\TRE_LCDL24),
                    QPATHTOF(TRE_LCD\TRE_LCDL26),
                    QPATHTOF(TRE_LCD\TRE_LCDL28),
                    QPATHTOF(TRE_LCD\TRE_LCDL30),
                    QPATHTOF(TRE_LCD\TRE_LCDL32),
                    QPATHTOF(TRE_LCD\TRE_LCDL34),
                    QPATHTOF(TRE_LCD\TRE_LCDL36),
                    QPATHTOF(TRE_LCD\TRE_LCDL38),
                    QPATHTOF(TRE_LCD\TRE_LCDL40),
                    QPATHTOF(TRE_LCD\TRE_LCDL44),
                    QPATHTOF(TRE_LCD\TRE_LCDL48),
                    QPATHTOF(TRE_LCD\TRE_LCDL52),
                    QPATHTOF(TRE_LCD\TRE_LCDL56),
                    QPATHTOF(TRE_LCD\TRE_LCDL60),
                    QPATHTOF(TRE_LCD\TRE_LCDL64)
                };
        spaceWidth = 0.5;
        spacing = 0;
    };
};
