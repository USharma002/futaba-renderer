# Textures API

## *struct* futaba::**Texture** <span class="src">textures/texture.cuh</span> { #api-Texture .api data-toc-label="Texture" }

Bitmap or procedural checkerboard. The loader keeps bitmap texels in LoadedScene::texels, one 32-bit word each, row 0 at the top; on the GPU each bitmap is a CUDA texture object, filtered in hardware. uv (0, 0) is the top-left corner, as in Mitsuba.

*field* **type** : [TextureType](#api-TextureType)
:   Bitmap or Checkerboard

*field* **format** : [TexelFormat](#api-TexelFormat)
:   Encoding of the texels

*field* **wrap** : [WrapMode](#api-WrapMode)
:   Repeat, Mirror or Clamp

*field* **bilinear** : bool
:   Bilinear or nearest filtering

*field* **offset, width, height**
:   Location and size of the image in LoadedScene::texels

*field* **object** : cudaTextureObject_t
:   The bitmap on the GPU, set by Scene::setTextures

*field* **uvScale, uvOffset** : [Point2f](math.md#api-Point3)
:   uv' = uv · uvScale + uvOffset (Mitsuba's to_uv)

*field* **color0, color1** : [Color3f](math.md#api-Vector3)
:   Checkerboard colours

*field* **mean** : [Color3f](math.md#api-Vector3)
:   Average colour

## *enum* futaba::**TexelFormat** <span class="src">textures/texture.cuh</span> { #api-TexelFormat .api data-toc-label="TexelFormat" }

Encoding of one texel word.

- **Value** `SRGB8`: 8-bit RGB, sRGB-encoded colour images
- **Value** `Linear8`: 8-bit RGB stored as is (normal and bump maps)
- **Value** `RGB9E5`: HDR: 9-bit mantissas with a shared 5-bit exponent
- **Value** `Grey8`: `Linear8` with equal channels, stored as one channel on the GPU

## *enum* futaba::**TextureType** <span class="src">textures/texture.cuh</span> { #api-TextureType .api data-toc-label="TextureType" }

What a [Texture](#api-Texture) evaluates.

- **Value** `Bitmap`: An image
- **Value** `Checkerboard`: Two colours alternating in uv

## *enum* futaba::**WrapMode** <span class="src">textures/texture.cuh</span> { #api-WrapMode .api data-toc-label="WrapMode" }

How a bitmap is looked up outside uv [0, 1].

- **Value** `Repeat`: Tiles the image
- **Value** `Mirror`: Tiles the image, flipping every other copy
- **Value** `Clamp`: Repeats the edge texels

## **futaba::evalTexture**(t, uv) → [Color3f](math.md#api-Vector3) <span class="src">textures/texture.cuh</span> { #api-evalTexture .api data-toc-label="evalTexture" }

- **Parameter** `t` ([Texture](#api-Texture))
- **Parameter** `uv` ([Point2f](math.md#api-Point3))
- **Returns** → [Color3f](math.md#api-Vector3): Linear RGB value. Bitmaps are only available on the GPU.

## **futaba::decodeTexel**(w, format) → [Color3f](math.md#api-Vector3) <span class="src">textures/texture.cuh</span> { #api-decodeTexel .api data-toc-label="decodeTexel" }

- **Parameter** `w` (uint32_t): Texel word
- **Parameter** `format` ([TexelFormat](#api-TexelFormat))
- **Returns** → [Color3f](math.md#api-Vector3): Linear RGB
