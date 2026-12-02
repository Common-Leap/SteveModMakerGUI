#pragma once

// Minecraft's standard cape atlas and the UV layout used by the generated
// 10x16x1 cape model. Keep these values shared by input validation, the GUI
// preview, CSS artwork, and the generated mod textures.
namespace CapeLayout {

inline constexpr int kAtlasWidth = 64;
inline constexpr int kAtlasHeight = 32;

inline constexpr int kFaceWidth = 10;
inline constexpr int kFaceHeight = 16;
inline constexpr int kModelDepth = 1;

// Minecraft box UV faces for a cape with u=0, v=0, width=10, height=16,
// depth=1, named for how the cape is worn:
//   top          (1, 0, 10x1)
//   bottom       (11, 0, 10x1)
//   left edge    (0, 1, 1x16)   on the wearer's left
//   outside      (1, 1, 10x16)  the decorated face seen from behind
//   right edge   (11, 1, 1x16)  on the wearer's right
//   inside       (12, 1, 10x16) the face against the wearer's back
inline constexpr int kTopX = 1;
inline constexpr int kTopY = 0;
inline constexpr int kBottomX = 11;
inline constexpr int kBottomY = 0;
inline constexpr int kLeftSideX = 0;
inline constexpr int kLeftSideY = 1;
inline constexpr int kOutsideX = 1;
inline constexpr int kOutsideY = 1;
inline constexpr int kRightSideX = 11;
inline constexpr int kRightSideY = 1;
inline constexpr int kInsideX = 12;
inline constexpr int kInsideY = 1;

inline constexpr int kRequiredWidth = kInsideX + kFaceWidth;
inline constexpr int kRequiredHeight = kInsideY + kFaceHeight;

inline constexpr bool HasRequiredFaceBounds(int width, int height) noexcept {
	return width >= kRequiredWidth && height >= kRequiredHeight;
}

} // namespace CapeLayout
