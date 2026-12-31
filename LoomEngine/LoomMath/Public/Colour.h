// © 2025 Ctrl Alt Delete Games. All rights reserved.

#pragma once

#include "Vector.h"

namespace Loom
{
    struct Colour32
    {
        uint8 R = 255, G = 255, B = 255, A = 255;
        constexpr bool operator==(const Colour32&) const = default;
    };

    struct Colour
    {
        float32 R = 1, G = 1, B = 1, A = 1;
        constexpr Colour() = default;
        constexpr Colour(float32 r, float32 g, float32 b, float32 a = 1) : R(r), G(g), B(b), A(a) {}
        constexpr explicit Colour(Vector3 rgb, float32 a = 1) : Colour(rgb.X, rgb.Y, rgb.Z, a) {}
        constexpr explicit Colour(Vector4 rgba) : Colour(rgba.X, rgba.Y, rgba.Z, rgba.W) {}
        constexpr bool operator==(const Colour&) const = default;
        constexpr Vector3 ToVector3() const { return {R, G, B}; }
        constexpr Vector4 ToVector4() const { return {R, G, B, A}; }
        static constexpr Colour White() { return {}; }
        static constexpr Colour Black() { return {0, 0, 0}; }
        static constexpr Colour Red() { return {1, 0, 0}; }
        static constexpr Colour Green() { return {0, 1, 0}; }
        static constexpr Colour Blue() { return {0, 0, 1}; }
        static constexpr Colour Yellow() { return {1, 1, 0}; }
        static constexpr Colour Cyan() { return {0, 1, 1}; }
        static constexpr Colour Magenta() { return {1, 0, 1}; }
        static constexpr Colour Grey() { return {0.5f, 0.5f, 0.5f}; }
        static constexpr Colour Transparent() { return {0, 0, 0, 0}; }
        constexpr Colour WithAlpha(float32 alpha) const { return {R, G, B, alpha}; }
        constexpr Colour Premultiplied() const { return {R * A, G * A, B * A, A}; }
        constexpr Colour Unpremultiplied() const { return A == 0 ? Transparent() : Colour(R / A, G / A, B / A, A); }
        constexpr float32 Luminance() const { return 0.2126f * R + 0.7152f * G + 0.0722f * B; }
        constexpr bool IsFinite() const { return ToVector4().IsFinite(); }
        constexpr bool IsNormalized() const
        {
            return IsFinite() && R >= 0 && R <= 1 && G >= 0 && G <= 1 && B >= 0 && B <= 1 && A >= 0 && A <= 1;
        }
        constexpr Colour Clamped() const
        {
            return {ClampChannel(R), ClampChannel(G), ClampChannel(B), ClampChannel(A)};
        }
        constexpr bool NearlyEquals(const Colour& b, float32 tolerance = Math::Tolerance<float32>) const
        {
            return ToVector4().NearlyEquals(b.ToVector4(), tolerance);
        }
        constexpr Colour operator+(const Colour& b) const { return Colour(ToVector4() + b.ToVector4()); }
        constexpr Colour operator-(const Colour& b) const { return Colour(ToVector4() - b.ToVector4()); }
        constexpr Colour operator*(const Colour& b) const { return Colour(ToVector4() * b.ToVector4()); }
        constexpr Colour operator*(float32 s) const { return Colour(ToVector4() * s); }
        constexpr Colour operator/(float32 s) const { return Colour(ToVector4() / s); }
        friend constexpr Colour operator*(float32 s, const Colour& c) { return c * s; }
        constexpr Colour& operator+=(const Colour& b) { return *this = *this + b; }
        constexpr Colour& operator-=(const Colour& b) { return *this = *this - b; }
        constexpr Colour& operator*=(const Colour& b) { return *this = *this * b; }
        constexpr Colour& operator*=(float32 s) { return *this = *this * s; }
        constexpr Colour& operator/=(float32 s) { return *this = *this / s; }
        static constexpr Colour Lerp(const Colour& a, const Colour& b, float32 t)
        {
            return Colour(Vector4::Lerp(a.ToVector4(), b.ToVector4(), t));
        }
        static constexpr Colour FromLinearRGBA8(Colour32 c)
        {
            return {c.R / 255.f, c.G / 255.f, c.B / 255.f, c.A / 255.f};
        }
        Colour32 ToLinearRGBA8() const { return {Byte(R), Byte(G), Byte(B), Byte(A)}; }
        static Colour FromSRGB(Vector4 c) { return {Decode(c.X), Decode(c.Y), Decode(c.Z), ClampChannel(c.W)}; }
        static Colour FromSRGB(Colour32 c) { return FromSRGB(FromLinearRGBA8(c).ToVector4()); }
        static Colour FromSRGB(uint8 r, uint8 g, uint8 b, uint8 a = 255) { return FromSRGB(Colour32{r, g, b, a}); }
        Vector4 ToSRGBVector() const { return {Encode(R), Encode(G), Encode(B), ClampChannel(A)}; }
        Colour32 ToSRGB() const
        {
            const auto c = ToSRGBVector();
            return {Byte(c.X), Byte(c.Y), Byte(c.Z), Byte(c.W)};
        }
        static Colour FromHex(uint32 rgba)
        {
            return FromSRGB(uint8(rgba >> 24), uint8(rgba >> 16), uint8(rgba >> 8), uint8(rgba));
        }
        uint32 ToHex() const
        {
            const auto c = ToSRGB();
            return (uint32(c.R) << 24) | (uint32(c.G) << 16) | (uint32(c.B) << 8) | c.A;
        }
        static Colour FromHSV(float32 hue, float32 saturation, float32 value, float32 alpha = 1)
        {
            if (!Math::IsFinite(hue))
            {
                throw std::domain_error("Invalid HSV hue");
            }
            const float32 h = Math::Mod(hue, Math::TwoPi<float32>) / (Math::Pi<float32> / 3);
            const float32 c = ClampChannel(saturation) * ClampChannel(value);
            const float32 x = c * (1 - Math::Abs(Math::Mod(h, 2.f) - 1));
            const float32 m = ClampChannel(value) - c;
            Vector3 rgb;
            switch (static_cast<int>(h))
            {
            case 0:
                rgb = {c, x, 0};
                break;
            case 1:
                rgb = {x, c, 0};
                break;
            case 2:
                rgb = {0, c, x};
                break;
            case 3:
                rgb = {0, x, c};
                break;
            case 4:
                rgb = {x, 0, c};
                break;
            default:
                rgb = {c, 0, x};
                break;
            }
            return Colour(rgb + m, ClampChannel(alpha));
        }
        Vector3 ToHSV() const
        {
            const Colour c = Clamped();
            const float32 high = Math::Max(c.R, Math::Max(c.G, c.B));
            const float32 low = Math::Min(c.R, Math::Min(c.G, c.B));
            const float32 d = high - low;
            if (d == 0)
            {
                return {0, 0, high};
            }
            const float32 h = high == c.R ? (c.G - c.B) / d : high == c.G ? (c.B - c.R) / d + 2 : (c.R - c.G) / d + 4;
            return {Math::Mod(h, 6.f) * (Math::Pi<float32> / 3), d / high, high};
        }

    private:
        static constexpr float32 ClampChannel(float32 v) { return Math::IsNaN(v) ? 0 : Math::Saturate(v); }
        static uint8 Byte(float32 v) { return static_cast<uint8>(Math::Round(255 * ClampChannel(v))); }
        static float32 Decode(float32 x)
        {
            x = ClampChannel(x);
            return x <= 0.04045f ? x / 12.92f : Math::Pow((x + 0.055f) / 1.055f, 2.4f);
        }
        static float32 Encode(float32 x)
        {
            x = ClampChannel(x);
            return x <= 0.0031308f ? 12.92f * x : 1.055f * Math::Pow(x, 1.f / 2.4f) - 0.055f;
        }
    };
    static_assert(sizeof(Colour32) == 4);
    static_assert(sizeof(Colour) == 4 * sizeof(float32));
} // namespace Loom

namespace Loom::Math
{
    constexpr Colour Lerp(const Colour& a, const Colour& b, float32 t) { return Colour::Lerp(a, b, t); }
    constexpr bool IsFinite(const Colour& c) { return c.IsFinite(); }
    constexpr bool IsNormalized(const Colour& c) { return c.IsNormalized(); }
    constexpr bool NearlyEqual(const Colour& a, const Colour& b, float32 tolerance = Tolerance<float32>)
    {
        return a.NearlyEquals(b, tolerance);
    }
    constexpr float32 Luminance(const Colour& c) { return c.Luminance(); }
    constexpr Colour Clamp(const Colour& c) { return c.Clamped(); }
    constexpr Colour Premultiply(const Colour& c) { return c.Premultiplied(); }
    constexpr Colour Unpremultiply(const Colour& c) { return c.Unpremultiplied(); }
} // namespace Loom::Math
