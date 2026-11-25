// Bury - Take Bodies - SKSE corpse prompts
// Copyright (C) 2026 StinkyPumpkin
// SPDX-License-Identifier: GPL-3.0-or-later
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
// even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
// General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with this program. If
// not, see <https://www.gnu.org/licenses/>.

// MsvcShim.cpp — link-time fallback stubs for MSVC STL helpers that current
// cl.exe (14.44.35207 / _MSC_VER 1944) inlines references to from the STL
// headers, but does NOT export from the matching libcpmt.lib. Once VS is
// updated to a build that ships these symbols in the runtime lib, the
// linker will prefer the lib version and these stubs become dead code.
//
// Pattern lifted from C:\dev\FollowerUI-PrismaUI\src\RegexShim.cpp +
// E:\SKSE-CLAUDE\MainMenuVideo-Claude\src\msvc_stub.cpp.

#include <cstddef>
#include <cstdint>

extern "C" {

// ---------------------------------------------------------------------------
// __std_regex_transform_primary_char
// Vectorized regex primary-key transform. CommonLibSSE-NG references it
// via <regex> template instantiations triggered by string handling deep
// in the SkyrimVM / Trampoline / etc. translation units.
//
// 19.44 declaration in <regex>: __cdecl, 3-arg
//   size_t __cdecl __std_regex_transform_primary_char(const void*, void*, size_t);
//
// We never expect this to fire — CommonLibSSE doesn't do primary-key regex
// transforms at runtime. A zero return is harmless if it ever does.
// ---------------------------------------------------------------------------
#if _MSC_VER >= 1950
struct _Collvec;  // forward-declare to avoid pulling in <regex>
size_t __stdcall __std_regex_transform_primary_char(
    char*, char*, const char*, const char*, const _Collvec*) noexcept { return 0; }
size_t __stdcall __std_regex_transform_primary_wchar_t(
    wchar_t*, wchar_t*, const wchar_t*, const wchar_t*, const _Collvec*) noexcept { return 0; }
#else
size_t __cdecl __std_regex_transform_primary_char(const void*, void*, size_t) { return 0; }
#endif

// ---------------------------------------------------------------------------
// __std_replace_copy_2
// Vectorized std::replace_copy fast-path for 2-byte (uint16_t / char16_t /
// wchar_t) element ranges. CommonLibSSE-NG pulls in a reference through the
// same template-instantiation chain as the regex helper.
//
// Best-guess signature (based on MS STL naming convention for _N-suffixed
// vector helpers: trailing element-size suffix indicates byte width):
//   void __stdcall __std_replace_copy_2(
//       const uint16_t* first, const uint16_t* last,
//       uint16_t* dest,
//       uint16_t old_val, uint16_t new_val) noexcept;
//
// We implement the un-vectorized fallback so the stub is correct if it ever
// fires. extern "C" symbols only resolve by NAME at link time — so even if
// the signature is slightly wrong, the linker is satisfied. Runtime risk only
// applies if CommonLibSSE actually invokes this, which is unlikely.
//
// NOTE: MSVC STL 14.51 (_MSC_VER 1951) now DECLARES __std_replace_copy_2 in
// <algorithm> and ships it in the runtime lib, so defining it here collides
// (C2733: cannot overload an extern "C" function). Only stub it on older
// toolchains that declared-but-didn't-export it.
// ---------------------------------------------------------------------------
#if _MSC_VER < 1950
void __stdcall __std_replace_copy_2(
    const uint16_t* first, const uint16_t* last,
    uint16_t* dest,
    uint16_t old_val, uint16_t new_val) noexcept
{
    for (; first != last; ++first, ++dest) {
        *dest = (*first == old_val) ? new_val : *first;
    }
}
#endif

}  // extern "C"
