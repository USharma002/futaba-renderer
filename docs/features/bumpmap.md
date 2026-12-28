# Bump map

## Description

The `bumpmap` wrapper reads a height from a texture and lights the surface as if it were raised by that height. The surface itself stays flat: only the shading normal changes. A [normal map](normalmap.md) stores the normals directly, while a bump map stores heights and the normals are computed from them.

## The raised surface

The height \(h\) is `scale` times the luminance of the texture. Every point \(p\) moves along its normal \(n\):

$$
p' = p + h\, n
$$

<figure class="diagram" id="raised">
<svg class="dg" role="img" viewBox="0 0 720 345" aria-label="Left: a height map in texture space, brighter where the surface is higher. Right: the surface raised by these heights, with the new tangents and normal at one point.">
  <defs>
    <marker id="bm-u" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,0 L10,5 L0,10 Z" style="fill: #e5483d"/></marker>
    <marker id="bm-v" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,0 L10,5 L0,10 Z" style="fill: #2fa35a"/></marker>
    <radialGradient id="bm-h" gradientUnits="userSpaceOnUse" cx="184" cy="146" r="168">
      <stop offset="0.000" stop-color="rgb(235, 235, 235)"/>
      <stop offset="0.125" stop-color="rgb(222, 222, 222)"/>
      <stop offset="0.250" stop-color="rgb(190, 190, 190)"/>
      <stop offset="0.375" stop-color="rgb(151, 151, 151)"/>
      <stop offset="0.500" stop-color="rgb(117, 117, 117)"/>
      <stop offset="0.625" stop-color="rgb(93, 93, 93)"/>
      <stop offset="0.750" stop-color="rgb(80, 80, 80)"/>
      <stop offset="0.875" stop-color="rgb(73, 73, 73)"/>
      <stop offset="1.000" stop-color="rgb(71, 71, 71)"/>
    </radialGradient>
    <marker id="bm-g" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto"><path d="M0,0 L10,5 L0,10 Z" style="fill: #ffe14a"/></marker>
  </defs>
  <rect x="40" y="50" width="240" height="240" style="fill: url(#bm-h)"/>
  <path d="M40.0 290.0 L304.0 290.0" style="fill: none; stroke: #e5483d; stroke-width: 2.5" marker-end="url(#bm-u)"/>
  <path d="M40.0 290.0 L40.0 26.0" style="fill: none; stroke: #2fa35a; stroke-width: 2.5" marker-end="url(#bm-v)"/>
  <path d="M187.6 218.0 L187.6 141.7 L124.0 141.7" style="fill: none; stroke: #1d1d1f; stroke-width: 1; stroke-dasharray: 4 3"/>
  <path d="M124.0 218.0 L187.6 141.7" style="fill: none; stroke: #ffe14a; stroke-width: 2.5" marker-end="url(#bm-g)"/>
  <path d="M124.0 218.0 L187.6 218.0" style="fill: none; stroke: #e5483d; stroke-width: 2.5" marker-end="url(#bm-u)"/>
  <path d="M124.0 218.0 L124.0 141.7" style="fill: none; stroke: #2fa35a; stroke-width: 2.5" marker-end="url(#bm-v)"/>
  <circle cx="124" cy="218" r="3.5" style="fill: #fff"/>
  <g style="--ink: #fff">
  <text x="116" y="234" text-anchor="end" class="m">p</text>
  <text x="156" y="238" text-anchor="middle" class="m">∂h/∂u</text>
  <text x="116" y="184" text-anchor="end" class="m">∂h/∂v</text>
  </g>
  <text x="196" y="145" class="m" style="fill: #1d1d1f"><tspan style="font-style: normal">∇</tspan><tspan dx="3">h</tspan></text>
  <text x="312" y="295" class="m">u</text>
  <text x="50" y="34" class="m">v</text>
  <text x="160" y="332" text-anchor="middle" class="label">Height map</text>
  <path d="M400.0 262.0 L616.2 312.6 L694.9 173.7 L478.7 123.1 Z" style="fill: var(--note); stroke: var(--dim); stroke-width: 1"/>
  <g style="stroke: #1d1d1f; stroke-opacity: 0.35; stroke-width: 0.6; stroke-linejoin: round">
    <path d="M473.0 70.8 L488.5 73.8 L494.1 64.4 L478.7 61.1 Z" fill="rgb(72, 72, 72)"/>
    <path d="M488.5 73.8 L503.9 76.2 L509.5 67.3 L494.1 64.4 Z" fill="rgb(73, 73, 73)"/>
    <path d="M503.9 76.2 L519.4 77.8 L525.0 69.7 L509.5 67.3 Z" fill="rgb(77, 77, 77)"/>
    <path d="M519.4 77.8 L534.8 78.5 L540.4 71.6 L525.0 69.7 Z" fill="rgb(82, 82, 82)"/>
    <path d="M534.8 78.5 L550.3 78.4 L555.9 73.1 L540.4 71.6 Z" fill="rgb(89, 89, 89)"/>
    <path d="M550.3 78.4 L565.7 78.1 L571.3 74.4 L555.9 73.1 Z" fill="rgb(97, 97, 97)"/>
    <path d="M565.7 78.1 L581.1 78.4 L586.8 76.1 L571.3 74.4 Z" fill="rgb(105, 105, 105)"/>
    <path d="M581.1 78.4 L596.6 80.2 L602.2 78.6 L586.8 76.1 Z" fill="rgb(110, 110, 110)"/>
    <path d="M596.6 80.2 L612.0 84.0 L617.6 82.4 L602.2 78.6 Z" fill="rgb(112, 112, 112)"/>
    <path d="M612.0 84.0 L627.5 89.8 L633.1 87.2 L617.6 82.4 Z" fill="rgb(109, 109, 109)"/>
    <path d="M627.5 89.8 L642.9 96.9 L648.5 92.9 L633.1 87.2 Z" fill="rgb(103, 103, 103)"/>
    <path d="M642.9 96.9 L658.4 104.5 L664.0 98.8 L648.5 92.9 Z" fill="rgb(95, 95, 95)"/>
    <path d="M658.4 104.5 L673.8 111.7 L679.4 104.5 L664.0 98.8 Z" fill="rgb(87, 87, 87)"/>
    <path d="M673.8 111.7 L689.2 118.1 L694.9 109.8 L679.4 104.5 Z" fill="rgb(81, 81, 81)"/>
    <path d="M467.4 80.5 L482.9 83.1 L488.5 73.8 L473.0 70.8 Z" fill="rgb(73, 73, 73)"/>
    <path d="M482.9 83.1 L498.3 84.9 L503.9 76.2 L488.5 73.8 Z" fill="rgb(76, 76, 76)"/>
    <path d="M498.3 84.9 L513.8 85.4 L519.4 77.8 L503.9 76.2 Z" fill="rgb(81, 81, 81)"/>
    <path d="M513.8 85.4 L529.2 84.5 L534.8 78.5 L519.4 77.8 Z" fill="rgb(89, 89, 89)"/>
    <path d="M529.2 84.5 L544.6 82.4 L550.3 78.4 L534.8 78.5 Z" fill="rgb(101, 101, 101)"/>
    <path d="M544.6 82.4 L560.1 80.0 L565.7 78.1 L550.3 78.4 Z" fill="rgb(114, 114, 114)"/>
    <path d="M560.1 80.0 L575.5 78.5 L581.1 78.4 L565.7 78.1 Z" fill="rgb(126, 126, 126)"/>
    <path d="M575.5 78.5 L591.0 79.3 L596.6 80.2 L581.1 78.4 Z" fill="rgb(135, 135, 135)"/>
    <path d="M591.0 79.3 L606.4 83.2 L612.0 84.0 L596.6 80.2 Z" fill="rgb(138, 138, 138)"/>
    <path d="M606.4 83.2 L621.9 90.2 L627.5 89.8 L612.0 84.0 Z" fill="rgb(134, 134, 134)"/>
    <path d="M621.9 90.2 L637.3 99.2 L642.9 96.9 L627.5 89.8 Z" fill="rgb(124, 124, 124)"/>
    <path d="M637.3 99.2 L652.7 108.9 L658.4 104.5 L642.9 96.9 Z" fill="rgb(111, 111, 111)"/>
    <path d="M652.7 108.9 L668.2 118.0 L673.8 111.7 L658.4 104.5 Z" fill="rgb(98, 98, 98)"/>
    <path d="M668.2 118.0 L683.6 125.9 L689.2 118.1 L673.8 111.7 Z" fill="rgb(87, 87, 87)"/>
    <path d="M461.8 90.1 L477.2 92.4 L482.9 83.1 L467.4 80.5 Z" fill="rgb(74, 74, 74)"/>
    <path d="M477.2 92.4 L492.7 93.4 L498.3 84.9 L482.9 83.1 Z" fill="rgb(78, 78, 78)"/>
    <path d="M492.7 93.4 L508.1 92.7 L513.8 85.4 L498.3 84.9 Z" fill="rgb(86, 86, 86)"/>
    <path d="M508.1 92.7 L523.6 90.1 L529.2 84.5 L513.8 85.4 Z" fill="rgb(98, 98, 98)"/>
    <path d="M523.6 90.1 L539.0 85.8 L544.6 82.4 L529.2 84.5 Z" fill="rgb(115, 115, 115)"/>
    <path d="M539.0 85.8 L554.5 81.0 L560.1 80.0 L544.6 82.4 Z" fill="rgb(134, 134, 134)"/>
    <path d="M554.5 81.0 L569.9 77.5 L575.5 78.5 L560.1 80.0 Z" fill="rgb(152, 152, 152)"/>
    <path d="M569.9 77.5 L585.3 77.3 L591.0 79.3 L575.5 78.5 Z" fill="rgb(165, 165, 165)"/>
    <path d="M585.3 77.3 L600.8 81.3 L606.4 83.2 L591.0 79.3 Z" fill="rgb(169, 169, 169)"/>
    <path d="M600.8 81.3 L616.2 89.6 L621.9 90.2 L606.4 83.2 Z" fill="rgb(163, 163, 163)"/>
    <path d="M616.2 89.6 L631.7 100.7 L637.3 99.2 L621.9 90.2 Z" fill="rgb(149, 149, 149)"/>
    <path d="M631.7 100.7 L647.1 112.7 L652.7 108.9 L637.3 99.2 Z" fill="rgb(130, 130, 130)"/>
    <path d="M647.1 112.7 L662.6 124.0 L668.2 118.0 L652.7 108.9 Z" fill="rgb(111, 111, 111)"/>
    <path d="M662.6 124.0 L678.0 133.5 L683.6 125.9 L668.2 118.0 Z" fill="rgb(95, 95, 95)"/>
    <path d="M456.2 99.8 L471.6 101.7 L477.2 92.4 L461.8 90.1 Z" fill="rgb(75, 75, 75)"/>
    <path d="M471.6 101.7 L487.1 102.1 L492.7 93.4 L477.2 92.4 Z" fill="rgb(81, 81, 81)"/>
    <path d="M487.1 102.1 L502.5 100.4 L508.1 92.7 L492.7 93.4 Z" fill="rgb(91, 91, 91)"/>
    <path d="M502.5 100.4 L518.0 96.1 L523.6 90.1 L508.1 92.7 Z" fill="rgb(107, 107, 107)"/>
    <path d="M518.0 96.1 L533.4 89.9 L539.0 85.8 L523.6 90.1 Z" fill="rgb(129, 129, 129)"/>
    <path d="M533.4 89.9 L548.8 83.0 L554.5 81.0 L539.0 85.8 Z" fill="rgb(154, 154, 154)"/>
    <path d="M548.8 83.0 L564.3 77.8 L569.9 77.5 L554.5 81.0 Z" fill="rgb(178, 178, 178)"/>
    <path d="M564.3 77.8 L579.7 76.6 L585.3 77.3 L569.9 77.5 Z" fill="rgb(195, 195, 195)"/>
    <path d="M579.7 76.6 L595.2 80.8 L600.8 81.3 L585.3 77.3 Z" fill="rgb(201, 201, 201)"/>
    <path d="M595.2 80.8 L610.6 90.2 L616.2 89.6 L600.8 81.3 Z" fill="rgb(193, 193, 193)"/>
    <path d="M610.6 90.2 L626.1 103.1 L631.7 100.7 L616.2 89.6 Z" fill="rgb(174, 174, 174)"/>
    <path d="M626.1 103.1 L641.5 117.3 L647.1 112.7 L631.7 100.7 Z" fill="rgb(149, 149, 149)"/>
    <path d="M641.5 117.3 L656.9 130.4 L662.6 124.0 L647.1 112.7 Z" fill="rgb(124, 124, 124)"/>
    <path d="M656.9 130.4 L672.4 141.4 L678.0 133.5 L662.6 124.0 Z" fill="rgb(103, 103, 103)"/>
    <path d="M450.6 109.6 L466.0 111.3 L471.6 101.7 L456.2 99.8 Z" fill="rgb(76, 76, 76)"/>
    <path d="M466.0 111.3 L481.5 111.3 L487.1 102.1 L471.6 101.7 Z" fill="rgb(83, 83, 83)"/>
    <path d="M481.5 111.3 L496.9 108.9 L502.5 100.4 L487.1 102.1 Z" fill="rgb(95, 95, 95)"/>
    <path d="M496.9 108.9 L512.3 103.7 L518.0 96.1 L502.5 100.4 Z" fill="rgb(114, 114, 114)"/>
    <path d="M512.3 103.7 L527.8 96.2 L533.4 89.9 L518.0 96.1 Z" fill="rgb(139, 139, 139)"/>
    <path d="M527.8 96.2 L543.2 88.1 L548.8 83.0 L533.4 89.9 Z" fill="rgb(169, 169, 169)"/>
    <path d="M543.2 88.1 L558.7 81.8 L564.3 77.8 L548.8 83.0 Z" fill="rgb(198, 198, 198)"/>
    <path d="M558.7 81.8 L574.1 79.9 L579.7 76.6 L564.3 77.8 Z" fill="rgb(218, 218, 218)"/>
    <path d="M574.1 79.9 L589.6 84.2 L595.2 80.8 L579.7 76.6 Z" fill="rgb(225, 225, 225)"/>
    <path d="M589.6 84.2 L605.0 94.3 L610.6 90.2 L595.2 80.8 Z" fill="rgb(215, 215, 215)"/>
    <path d="M605.0 94.3 L620.4 108.4 L626.1 103.1 L610.6 90.2 Z" fill="rgb(193, 193, 193)"/>
    <path d="M620.4 108.4 L635.9 123.8 L641.5 117.3 L626.1 103.1 Z" fill="rgb(163, 163, 163)"/>
    <path d="M635.9 123.8 L651.3 138.2 L656.9 130.4 L641.5 117.3 Z" fill="rgb(134, 134, 134)"/>
    <path d="M651.3 138.2 L666.8 150.0 L672.4 141.4 L656.9 130.4 Z" fill="rgb(109, 109, 109)"/>
    <path d="M444.9 119.5 L460.4 121.2 L466.0 111.3 L450.6 109.6 Z" fill="rgb(76, 76, 76)"/>
    <path d="M460.4 121.2 L475.8 121.1 L481.5 111.3 L466.0 111.3 Z" fill="rgb(83, 83, 83)"/>
    <path d="M475.8 121.1 L491.3 118.6 L496.9 108.9 L481.5 111.3 Z" fill="rgb(96, 96, 96)"/>
    <path d="M491.3 118.6 L506.7 113.4 L512.3 103.7 L496.9 108.9 Z" fill="rgb(117, 117, 117)"/>
    <path d="M506.7 113.4 L522.2 105.8 L527.8 96.2 L512.3 103.7 Z" fill="rgb(144, 144, 144)"/>
    <path d="M522.2 105.8 L537.6 97.5 L543.2 88.1 L527.8 96.2 Z" fill="rgb(176, 176, 176)"/>
    <path d="M537.6 97.5 L553.0 91.1 L558.7 81.8 L543.2 88.1 Z" fill="rgb(206, 206, 206)"/>
    <path d="M553.0 91.1 L568.5 89.2 L574.1 79.9 L558.7 81.8 Z" fill="rgb(228, 228, 228)"/>
    <path d="M568.5 89.2 L583.9 93.5 L589.6 84.2 L574.1 79.9 Z" fill="rgb(235, 235, 235)"/>
    <path d="M583.9 93.5 L599.4 103.7 L605.0 94.3 L589.6 84.2 Z" fill="rgb(225, 225, 225)"/>
    <path d="M599.4 103.7 L614.8 117.9 L620.4 108.4 L605.0 94.3 Z" fill="rgb(201, 201, 201)"/>
    <path d="M614.8 117.9 L630.3 133.4 L635.9 123.8 L620.4 108.4 Z" fill="rgb(169, 169, 169)"/>
    <path d="M630.3 133.4 L645.7 147.9 L651.3 138.2 L635.9 123.8 Z" fill="rgb(138, 138, 138)"/>
    <path d="M645.7 147.9 L661.1 159.8 L666.8 150.0 L651.3 138.2 Z" fill="rgb(112, 112, 112)"/>
    <path d="M439.3 129.5 L454.8 131.4 L460.4 121.2 L444.9 119.5 Z" fill="rgb(76, 76, 76)"/>
    <path d="M454.8 131.4 L470.2 131.7 L475.8 121.1 L460.4 121.2 Z" fill="rgb(83, 83, 83)"/>
    <path d="M470.2 131.7 L485.7 129.8 L491.3 118.6 L475.8 121.1 Z" fill="rgb(95, 95, 95)"/>
    <path d="M485.7 129.8 L501.1 125.3 L506.7 113.4 L491.3 118.6 Z" fill="rgb(115, 115, 115)"/>
    <path d="M501.1 125.3 L516.5 118.7 L522.2 105.8 L506.7 113.4 Z" fill="rgb(141, 141, 141)"/>
    <path d="M516.5 118.7 L532.0 111.5 L537.6 97.5 L522.2 105.8 Z" fill="rgb(171, 171, 171)"/>
    <path d="M532.0 111.5 L547.4 106.0 L553.0 91.1 L537.6 97.5 Z" fill="rgb(201, 201, 201)"/>
    <path d="M547.4 106.0 L562.9 104.6 L568.5 89.2 L553.0 91.1 Z" fill="rgb(221, 221, 221)"/>
    <path d="M562.9 104.6 L578.3 108.8 L583.9 93.5 L568.5 89.2 Z" fill="rgb(228, 228, 228)"/>
    <path d="M578.3 108.8 L593.8 118.4 L599.4 103.7 L583.9 93.5 Z" fill="rgb(218, 218, 218)"/>
    <path d="M593.8 118.4 L609.2 131.7 L614.8 117.9 L599.4 103.7 Z" fill="rgb(195, 195, 195)"/>
    <path d="M609.2 131.7 L624.6 146.2 L630.3 133.4 L614.8 117.9 Z" fill="rgb(165, 165, 165)"/>
    <path d="M624.6 146.2 L640.1 159.6 L645.7 147.9 L630.3 133.4 Z" fill="rgb(135, 135, 135)"/>
    <path d="M640.1 159.6 L655.5 170.8 L661.1 159.8 L645.7 147.9 Z" fill="rgb(110, 110, 110)"/>
    <path d="M433.7 139.7 L449.2 141.9 L454.8 131.4 L439.3 129.5 Z" fill="rgb(75, 75, 75)"/>
    <path d="M449.2 141.9 L464.6 142.8 L470.2 131.7 L454.8 131.4 Z" fill="rgb(81, 81, 81)"/>
    <path d="M464.6 142.8 L480.0 141.9 L485.7 129.8 L470.2 131.7 Z" fill="rgb(92, 92, 92)"/>
    <path d="M480.0 141.9 L495.5 138.9 L501.1 125.3 L485.7 129.8 Z" fill="rgb(108, 108, 108)"/>
    <path d="M495.5 138.9 L510.9 134.1 L516.5 118.7 L501.1 125.3 Z" fill="rgb(131, 131, 131)"/>
    <path d="M510.9 134.1 L526.4 128.9 L532.0 111.5 L516.5 118.7 Z" fill="rgb(158, 158, 158)"/>
    <path d="M526.4 128.9 L541.8 125.1 L547.4 106.0 L532.0 111.5 Z" fill="rgb(183, 183, 183)"/>
    <path d="M541.8 125.1 L557.3 124.6 L562.9 104.6 L547.4 106.0 Z" fill="rgb(201, 201, 201)"/>
    <path d="M557.3 124.6 L572.7 128.7 L578.3 108.8 L562.9 104.6 Z" fill="rgb(206, 206, 206)"/>
    <path d="M572.7 128.7 L588.1 137.2 L593.8 118.4 L578.3 108.8 Z" fill="rgb(198, 198, 198)"/>
    <path d="M588.1 137.2 L603.6 148.7 L609.2 131.7 L593.8 118.4 Z" fill="rgb(178, 178, 178)"/>
    <path d="M603.6 148.7 L619.0 161.2 L624.6 146.2 L609.2 131.7 Z" fill="rgb(152, 152, 152)"/>
    <path d="M619.0 161.2 L634.5 172.9 L640.1 159.6 L624.6 146.2 Z" fill="rgb(126, 126, 126)"/>
    <path d="M634.5 172.9 L649.9 182.7 L655.5 170.8 L640.1 159.6 Z" fill="rgb(105, 105, 105)"/>
    <path d="M428.1 149.9 L443.5 152.5 L449.2 141.9 L433.7 139.7 Z" fill="rgb(74, 74, 74)"/>
    <path d="M443.5 152.5 L459.0 154.1 L464.6 142.8 L449.2 141.9 Z" fill="rgb(79, 79, 79)"/>
    <path d="M459.0 154.1 L474.4 154.4 L480.0 141.9 L464.6 142.8 Z" fill="rgb(87, 87, 87)"/>
    <path d="M474.4 154.4 L489.9 153.1 L495.5 138.9 L480.0 141.9 Z" fill="rgb(100, 100, 100)"/>
    <path d="M489.9 153.1 L505.3 150.6 L510.9 134.1 L495.5 138.9 Z" fill="rgb(118, 118, 118)"/>
    <path d="M505.3 150.6 L520.8 147.7 L526.4 128.9 L510.9 134.1 Z" fill="rgb(138, 138, 138)"/>
    <path d="M520.8 147.7 L536.2 145.8 L541.8 125.1 L526.4 128.9 Z" fill="rgb(158, 158, 158)"/>
    <path d="M536.2 145.8 L551.6 146.4 L557.3 124.6 L541.8 125.1 Z" fill="rgb(171, 171, 171)"/>
    <path d="M551.6 146.4 L567.1 150.4 L572.7 128.7 L557.3 124.6 Z" fill="rgb(176, 176, 176)"/>
    <path d="M567.1 150.4 L582.5 157.6 L588.1 137.2 L572.7 128.7 Z" fill="rgb(169, 169, 169)"/>
    <path d="M582.5 157.6 L598.0 167.0 L603.6 148.7 L588.1 137.2 Z" fill="rgb(154, 154, 154)"/>
    <path d="M598.0 167.0 L613.4 177.2 L619.0 161.2 L603.6 148.7 Z" fill="rgb(134, 134, 134)"/>
    <path d="M613.4 177.2 L628.8 186.7 L634.5 172.9 L619.0 161.2 Z" fill="rgb(114, 114, 114)"/>
    <path d="M628.9 186.7 L644.3 194.9 L649.9 182.7 L634.5 172.9 Z" fill="rgb(97, 97, 97)"/>
    <path d="M422.5 160.1 L437.9 163.0 L443.5 152.5 L428.1 149.9 Z" fill="rgb(73, 73, 73)"/>
    <path d="M437.9 163.0 L453.4 165.3 L459.0 154.1 L443.5 152.5 Z" fill="rgb(76, 76, 76)"/>
    <path d="M453.4 165.3 L468.8 166.7 L474.4 154.4 L459.0 154.1 Z" fill="rgb(82, 82, 82)"/>
    <path d="M468.8 166.7 L484.2 167.1 L489.9 153.1 L474.4 154.4 Z" fill="rgb(91, 91, 91)"/>
    <path d="M484.2 167.1 L499.7 166.6 L505.3 150.6 L489.9 153.1 Z" fill="rgb(103, 103, 103)"/>
    <path d="M499.7 166.6 L515.1 165.9 L520.8 147.7 L505.3 150.6 Z" fill="rgb(118, 118, 118)"/>
    <path d="M515.1 165.9 L530.6 165.9 L536.2 145.8 L520.8 147.7 Z" fill="rgb(131, 131, 131)"/>
    <path d="M530.6 165.9 L546.0 167.5 L551.6 146.4 L536.2 145.8 Z" fill="rgb(141, 141, 141)"/>
    <path d="M546.0 167.5 L561.5 171.4 L567.1 150.4 L551.6 146.4 Z" fill="rgb(144, 144, 144)"/>
    <path d="M561.5 171.4 L576.9 177.4 L582.5 157.6 L567.1 150.4 Z" fill="rgb(139, 139, 139)"/>
    <path d="M576.9 177.4 L592.3 184.8 L598.0 167.0 L582.5 157.6 Z" fill="rgb(129, 129, 129)"/>
    <path d="M592.3 184.8 L607.8 192.8 L613.4 177.2 L598.0 167.0 Z" fill="rgb(115, 115, 115)"/>
    <path d="M607.8 192.8 L623.2 200.3 L628.8 186.7 L613.4 177.2 Z" fill="rgb(101, 101, 101)"/>
    <path d="M623.2 200.3 L638.7 207.0 L644.3 194.9 L628.9 186.7 Z" fill="rgb(89, 89, 89)"/>
    <path d="M416.9 170.2 L432.3 173.4 L437.9 163.0 L422.5 160.1 Z" fill="rgb(72, 72, 72)"/>
    <path d="M432.3 173.4 L447.7 176.3 L453.4 165.3 L437.9 163.0 Z" fill="rgb(74, 74, 74)"/>
    <path d="M447.7 176.3 L463.2 178.6 L468.8 166.7 L453.4 165.3 Z" fill="rgb(77, 77, 77)"/>
    <path d="M463.2 178.6 L478.6 180.2 L484.2 167.1 L468.8 166.7 Z" fill="rgb(83, 83, 83)"/>
    <path d="M478.6 180.2 L494.1 181.4 L499.7 166.6 L484.2 167.1 Z" fill="rgb(91, 91, 91)"/>
    <path d="M494.1 181.4 L509.5 182.5 L515.1 165.9 L499.7 166.6 Z" fill="rgb(100, 100, 100)"/>
    <path d="M509.5 182.5 L525.0 183.9 L530.6 165.9 L515.1 165.9 Z" fill="rgb(108, 108, 108)"/>
    <path d="M525.0 183.9 L540.4 186.3 L546.0 167.5 L530.6 165.9 Z" fill="rgb(115, 115, 115)"/>
    <path d="M540.4 186.3 L555.8 190.1 L561.5 171.4 L546.0 167.5 Z" fill="rgb(117, 117, 117)"/>
    <path d="M555.8 190.1 L571.3 195.1 L576.9 177.4 L561.5 171.4 Z" fill="rgb(114, 114, 114)"/>
    <path d="M571.3 195.1 L586.7 201.0 L592.3 184.8 L576.9 177.4 Z" fill="rgb(107, 107, 107)"/>
    <path d="M586.7 201.0 L602.2 207.2 L607.8 192.8 L592.3 184.8 Z" fill="rgb(98, 98, 98)"/>
    <path d="M602.2 207.2 L617.6 213.2 L623.2 200.3 L607.8 192.8 Z" fill="rgb(89, 89, 89)"/>
    <path d="M617.6 213.2 L633.1 218.6 L638.7 207.0 L623.2 200.3 Z" fill="rgb(82, 82, 82)"/>
    <path d="M411.2 180.3 L426.7 183.7 L432.3 173.4 L416.9 170.2 Z" fill="rgb(71, 71, 71)"/>
    <path d="M426.7 183.7 L442.1 186.9 L447.7 176.3 L432.3 173.4 Z" fill="rgb(72, 72, 72)"/>
    <path d="M442.1 186.9 L457.6 189.8 L463.2 178.6 L447.7 176.3 Z" fill="rgb(74, 74, 74)"/>
    <path d="M457.6 189.8 L473.0 192.4 L478.6 180.2 L463.2 178.6 Z" fill="rgb(77, 77, 77)"/>
    <path d="M473.0 192.4 L488.5 194.7 L494.1 181.4 L478.6 180.2 Z" fill="rgb(82, 82, 82)"/>
    <path d="M488.5 194.7 L503.9 196.9 L509.5 182.5 L494.1 181.4 Z" fill="rgb(87, 87, 87)"/>
    <path d="M503.9 196.9 L519.3 199.4 L525.0 183.9 L509.5 182.5 Z" fill="rgb(92, 92, 92)"/>
    <path d="M519.3 199.4 L534.8 202.3 L540.4 186.3 L525.0 183.9 Z" fill="rgb(95, 95, 95)"/>
    <path d="M534.8 202.3 L550.2 206.0 L555.8 190.1 L540.4 186.3 Z" fill="rgb(96, 96, 96)"/>
    <path d="M550.2 206.0 L565.7 210.4 L571.3 195.1 L555.8 190.1 Z" fill="rgb(95, 95, 95)"/>
    <path d="M565.7 210.4 L581.1 215.3 L586.7 201.0 L571.3 195.1 Z" fill="rgb(91, 91, 91)"/>
    <path d="M581.1 215.3 L596.6 220.3 L602.2 207.2 L586.7 201.0 Z" fill="rgb(86, 86, 86)"/>
    <path d="M596.6 220.3 L612.0 225.1 L617.6 213.2 L602.2 207.2 Z" fill="rgb(81, 81, 81)"/>
    <path d="M612.0 225.1 L627.4 229.7 L633.1 218.6 L617.6 213.2 Z" fill="rgb(77, 77, 77)"/>
    <path d="M405.6 190.3 L421.1 193.8 L426.7 183.7 L411.2 180.3 Z" fill="rgb(71, 71, 71)"/>
    <path d="M421.1 193.8 L436.5 197.2 L442.1 186.9 L426.7 183.7 Z" fill="rgb(71, 71, 71)"/>
    <path d="M436.5 197.2 L451.9 200.5 L457.6 189.8 L442.1 186.9 Z" fill="rgb(72, 72, 72)"/>
    <path d="M451.9 200.5 L467.4 203.6 L473.0 192.4 L457.6 189.8 Z" fill="rgb(74, 74, 74)"/>
    <path d="M467.4 203.6 L482.8 206.6 L488.5 194.7 L473.0 192.4 Z" fill="rgb(76, 76, 76)"/>
    <path d="M482.8 206.6 L498.3 209.6 L503.9 196.9 L488.5 194.7 Z" fill="rgb(79, 79, 79)"/>
    <path d="M498.3 209.6 L513.7 212.6 L519.3 199.4 L503.9 196.9 Z" fill="rgb(81, 81, 81)"/>
    <path d="M513.7 212.6 L529.2 215.9 L534.8 202.3 L519.3 199.4 Z" fill="rgb(83, 83, 83)"/>
    <path d="M529.2 215.9 L544.6 219.6 L550.2 206.0 L534.8 202.3 Z" fill="rgb(83, 83, 83)"/>
    <path d="M544.6 219.6 L560.0 223.6 L565.7 210.4 L550.2 206.0 Z" fill="rgb(83, 83, 83)"/>
    <path d="M560.0 223.6 L575.5 227.8 L581.1 215.3 L565.7 210.4 Z" fill="rgb(81, 81, 81)"/>
    <path d="M575.5 227.8 L590.9 232.0 L596.6 220.3 L581.1 215.3 Z" fill="rgb(78, 78, 78)"/>
    <path d="M590.9 232.0 L606.4 236.3 L612.0 225.1 L596.6 220.3 Z" fill="rgb(76, 76, 76)"/>
    <path d="M606.4 236.3 L621.8 240.4 L627.4 229.7 L612.0 225.1 Z" fill="rgb(73, 73, 73)"/>
    <path d="M400.0 200.3 L415.4 203.9 L421.1 193.8 L405.6 190.3 Z" fill="rgb(70, 70, 70)"/>
    <path d="M415.4 203.9 L430.9 207.4 L436.5 197.2 L421.1 193.8 Z" fill="rgb(71, 71, 71)"/>
    <path d="M430.9 207.4 L446.3 210.9 L451.9 200.5 L436.5 197.2 Z" fill="rgb(71, 71, 71)"/>
    <path d="M446.3 210.9 L461.8 214.3 L467.4 203.6 L451.9 200.5 Z" fill="rgb(72, 72, 72)"/>
    <path d="M461.8 214.3 L477.2 217.6 L482.8 206.6 L467.4 203.6 Z" fill="rgb(73, 73, 73)"/>
    <path d="M477.2 217.6 L492.7 220.9 L498.3 209.6 L482.8 206.6 Z" fill="rgb(74, 74, 74)"/>
    <path d="M492.7 220.9 L508.1 224.3 L513.7 212.6 L498.3 209.6 Z" fill="rgb(75, 75, 75)"/>
    <path d="M508.1 224.3 L523.5 227.8 L529.2 215.9 L513.7 212.6 Z" fill="rgb(76, 76, 76)"/>
    <path d="M523.5 227.8 L539.0 231.4 L544.6 219.6 L529.2 215.9 Z" fill="rgb(76, 76, 76)"/>
    <path d="M539.0 231.4 L554.4 235.2 L560.0 223.6 L544.6 219.6 Z" fill="rgb(76, 76, 76)"/>
    <path d="M554.4 235.2 L569.9 239.0 L575.5 227.8 L560.0 223.6 Z" fill="rgb(75, 75, 75)"/>
    <path d="M569.9 239.0 L585.3 243.0 L590.9 232.0 L575.5 227.8 Z" fill="rgb(74, 74, 74)"/>
    <path d="M585.3 243.0 L600.8 246.8 L606.4 236.3 L590.9 232.0 Z" fill="rgb(73, 73, 73)"/>
    <path d="M600.8 246.8 L616.2 250.7 L621.8 240.4 L606.4 236.3 Z" fill="rgb(72, 72, 72)"/>
  </g>
  <path class="ln dash" d="M499.3 238.0 L499.3 163.6"/>
  <path d="M499.3 163.6 L577.1 158.1" style="fill: none; stroke: #e5483d; stroke-width: 3" marker-end="url(#bm-u)"/>
  <path d="M499.3 163.6 L527.6 85.1" style="fill: none; stroke: #2fa35a; stroke-width: 3" marker-end="url(#bm-v)"/>
  <path class="acc" d="M499.3 163.6 L457.1 115.5" style="stroke-width: 3" marker-end="url(#dg-arrow-acc)"/>
  <circle cx="499.3" cy="238.0" r="3.5"/>
  <circle cx="499.3" cy="163.6" r="3.5" style="fill: #fff"/>
  <text x="507" y="250" class="m">p</text>
  <text x="451" y="111" text-anchor="end" class="m">n′</text>
  <g style="--ink: #fff">
  <text x="505" y="182" class="m">p′</text>
  <text x="583" y="172" class="m">T′</text>
  <text x="518" y="93" text-anchor="end" class="m">B′</text>
  </g>
  <text x="491" y="234" text-anchor="end" class="m">h n</text>
  <text x="548" y="332" text-anchor="middle" class="label">Raised surface</text>
</svg>
<figcaption>Bright texels are high. The gradient \(\nabla h\) points uphill, and its parts along \(u\) and \(v\) are \(\partial h / \partial u\) and \(\partial h / \partial v\). They tilt the tangents \(T'\) and \(B'\) of the raised surface, so its normal \(n'\) leans downhill.</figcaption>
</figure>

The raised surface is never built. Its normal \(n'\) at \(p'\) is computed and used at \(p\) on the flat one.

## The new tangents

The tangents of the flat surface are the texture's axes in world space, solved for in [Normal map](normalmap.md#solving-for-t-and-b):

$$
T = \frac{\partial p}{\partial u} \qquad B = \frac{\partial p}{\partial v}
$$

The tangents of the raised surface are the same derivatives of \(p'\). With the product rule:

$$
T' = \frac{\partial p'}{\partial u} = T + \frac{\partial h}{\partial u}\, n + h\, \frac{\partial n}{\partial u}
$$

The last term is dropped. It is zero on a flat surface, and small when \(h\) is small compared with the curvature radius. The same for \(v\) gives

$$
T' = T + \frac{\partial h}{\partial u}\, n
\qquad
B' = B + \frac{\partial h}{\partial v}\, n
$$

A step along \(u\) still moves by \(T\), but it now also climbs along \(n\) by the gradient \(\partial h / \partial u\):

<figure class="diagram" id="slopes">
<svg class="dg" role="img" viewBox="0 0 500 285" aria-label="The flat tangents T and B. Each is lifted along n by the slope of the height in its direction, giving T prime and B prime. The new normal is perpendicular to both.">
  <path d="M150.0 220.0 L323.9 260.7 L387.2 149.0 L213.3 108.3 Z" style="fill: var(--note); stroke: var(--dim); stroke-width: 1"/>
  <path d="M150.0 220.0 L323.9 207.7 L387.2 32.3 L213.3 44.6 Z" style="fill: var(--accent); fill-opacity: 0.22; stroke: var(--accent); stroke-width: 1"/>
  <path d="M150.0 220.0 L323.9 260.7" style="fill: none; stroke: #e5483d; stroke-width: 1.8" marker-end="url(#bm-u)"/>
  <path d="M150.0 220.0 L213.3 108.3" style="fill: none; stroke: #2fa35a; stroke-width: 1.8" marker-end="url(#bm-v)"/>
  <path class="ln dash" d="M150.0 220.0 L150.0 85.4" marker-end="url(#dg-arrow)"/>
  <path class="ln" d="M323.9 260.7 L323.9 207.7" marker-end="url(#dg-arrow)"/>
  <path class="ln" d="M213.3 108.3 L213.3 44.6" marker-end="url(#dg-arrow)"/>
  <path d="M150.0 220.0 L323.9 207.7" style="fill: none; stroke: #e5483d; stroke-width: 3" marker-end="url(#bm-u)"/>
  <path d="M150.0 220.0 L213.3 44.6" style="fill: none; stroke: #2fa35a; stroke-width: 3" marker-end="url(#bm-v)"/>
  <path class="acc" d="M150.0 220.0 L73.3 132.4" style="stroke-width: 3" marker-end="url(#dg-arrow-acc)"/>
  <circle cx="150.0" cy="220.0" r="3.5"/>
  <text x="330" y="273" class="m">T</text>
  <text x="221" y="124" class="m">B</text>
  <text x="150" y="77" text-anchor="middle" class="m">n</text>
  <text x="65" y="128" text-anchor="end" class="m">n′</text>
  <text x="334" y="212" class="m">T′</text>
  <text x="217" y="35" class="m">B′</text>
  <text x="317" y="238" text-anchor="end" class="m">(∂h/∂u) n</text>
  <text x="223" y="80" class="m">(∂h/∂v) n</text>
</svg>
<figcaption>Each gradient lifts one tangent along \(n\). \(T'\) and \(B'\) span the tilted plane, and \(n'\) is perpendicular to it.</figcaption>
</figure>

!!! note

    \(n\) is the shading normal, which on a smooth mesh is not exactly perpendicular to \(T\) and \(B\). Their parts along \(n\) are removed first, so a constant height gives back \(n\) itself.

## The new normal

The normal is perpendicular to both tangents:

$$
n' = \pm \operatorname{normalize}(T' \times B')
$$

with the sign that puts it on the same side as \(n\).

To see what the gradients do, take \(T\) and \(B\) as perpendicular unit vectors with \(T \times B = n\). Then \(n \times B = -T\) and \(T \times n = -B\), and the cross product expands to

$$
T' \times B'
= T \times B + \frac{\partial h}{\partial u}\, (n \times B) + \frac{\partial h}{\partial v}\, (T \times n)
= n - \frac{\partial h}{\partial u}\, T - \frac{\partial h}{\partial v}\, B
$$

The normal leans away from the direction in which the height grows. Only the gradients appear, so adding a constant to the whole map changes nothing.

## The gradient of the height

The gradients come from central differences, one texel to each side:

$$
\frac{\partial h}{\partial u} \approx \frac{h(u + \Delta u, v) - h(u - \Delta u, v)}{2\, \Delta u}
$$

For an image \(W\) texels wide, \(\Delta u = 1 / W\). A `to_uv` transform changes how many texels one unit of \(u\) covers. If it maps a step along \(u\) to \((a, b)\) in the image, then

$$
\Delta u = \frac{1}{\sqrt{(W a)^2 + (H b)^2}}
$$

A smaller step would mostly stay inside one texel, and a larger one would blur the detail. \(v\) works the same way.

## The new frame

The BSDF gets a frame around \(n'\). Its tangent \(s'\) follows \(T'\), and \(t' = n' \times s'\).

## Limits

- Only the shading changes. The geometry stays flat, so silhouettes and shadows do too.
- The mesh needs texture coordinates. Without them \(T\) and \(B\) are zero and the frame is left as it is.
- If a material also has a normal map, the bump map replaces it.

## Parameters

| Name | Type | Default | Meaning |
|---|---|---|---|
| nested texture | texture | — | The height, read raw |
| `scale` | float | 1 | Multiplies the height |

## Files

- `src/bsdfs/bump_map.cuh`
- `src/scene/scene.cuh` (`Scene::bsdf`)

## API

[`bumpMapFrame`](../api/bsdf.md#api-bumpMapFrame), [`Frame`](../api/math.md#api-Frame), [`Texture`](../api/textures.md#api-Texture), [`Material`](../api/bsdf.md#api-Material).

All entries: [BSDFs API](../api/bsdf.md).

## Renders

<figure>
<div class="compare">
<img alt="Futaba" src="../images/bumpmap_futaba.jpg"/>
<img alt="Mitsuba 3" src="../images/bumpmap_ref.jpg"/>
</div>
<figcaption>Plastic eggs with no map, a bump map and a normal map. Left: Futaba, right: Mitsuba 3.</figcaption>
</figure>
