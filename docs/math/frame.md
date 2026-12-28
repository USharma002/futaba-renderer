# Frame

## Description

A `Frame` is three perpendicular unit vectors at a surface point: the tangent \(s\), the bitangent \(t\) and the normal \(n\). BSDFs work in its local coordinates, where the normal is always \(+z\):

<figure class="diagram">
<svg class="dg" viewBox="0 0 640 312" role="img" aria-label="A direction v in the frame s, t, n of a tilted surface, and the same direction in local axes x, y, z">
  <path d="M123.8,190 L118.1,191.2 L112.6,192.9 L107.3,195.2 L102.3,198 L97.5,201.3 L92.8,205.2 L88.4,209.6 L84.3,214.6 L80.3,220.1 L76.6,226.2 L73,232.7 L69.7,239.9 L66.6,247.6 L63.8,255.8 L61.1,264.5 L58.7,273.8 L58.7,273.8 L65.5,268.9 L72.6,264.4 L79.8,260.6 L87.3,257.2 L95,254.4 L102.9,252.1 L111.1,250.4 L119.4,249.2 L128,248.6 L136.8,248.5 L145.8,249 L155.1,250 L164.5,251.5 L174.2,253.6 L184.1,256.2 L194.2,259.4 L194.2,259.4 L196.6,250 L199.3,241.3 L202.1,233.1 L205.2,225.4 L208.5,218.3 L212.1,211.7 L215.8,205.6 L219.8,200.1 L223.9,195.1 L228.3,190.7 L233,186.8 L237.8,183.5 L242.8,180.7 L248.1,178.4 L253.6,176.7 L259.3,175.5 L259.3,175.5 L249.2,172.4 L239.3,169.8 L229.7,167.7 L220.2,166.2 L211,165.2 L201.9,164.7 L193.1,164.8 L184.6,165.4 L176.2,166.6 L168.1,168.3 L160.1,170.6 L152.4,173.4 L145,176.7 L137.7,180.6 L130.7,185.1 L123.8,190 Z" style="fill: var(--accent); fill-opacity: 0.14; stroke: var(--dim); stroke-width: 1.3"/>
  <path d="M102.3,198 L109.1,193 L116.2,188.6 L123.4,184.7 L130.9,181.3 L138.6,178.5 L146.5,176.3 L154.7,174.6 L163,173.4 L171.6,172.8 L180.4,172.7 L189.4,173.1 L198.7,174.1 L208.1,175.6 L217.8,177.7 L227.7,180.3 L237.8,183.5" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M152.4,173.4 L146.7,174.6 L141.2,176.3 L136,178.5 L130.9,181.3 L126.1,184.7 L121.5,188.6 L117.1,193 L112.9,198 L108.9,203.5 L105.2,209.5 L101.7,216.1 L98.3,223.2 L95.3,230.9 L92.4,239.1 L89.8,247.9 L87.3,257.2" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M84.3,214.6 L91.1,209.6 L98.1,205.2 L105.4,201.3 L112.9,198 L120.6,195.2 L128.5,192.9 L136.6,191.2 L145,190 L153.6,189.4 L162.4,189.3 L171.4,189.7 L180.6,190.7 L190.1,192.2 L199.8,194.3 L209.6,196.9 L219.8,200.1" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M184.6,165.4 L178.9,166.6 L173.4,168.3 L168.1,170.6 L163,173.4 L158.2,176.7 L153.6,180.6 L149.2,185 L145,190 L141,195.5 L137.3,201.6 L133.8,208.2 L130.5,215.3 L127.4,223 L124.5,231.2 L121.9,239.9 L119.4,249.2" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M69.7,239.9 L76.6,234.9 L83.6,230.5 L90.9,226.6 L98.3,223.2 L106.1,220.4 L114,218.2 L122.1,216.5 L130.5,215.3 L139.1,214.7 L147.8,214.6 L156.9,215 L166.1,216 L175.6,217.5 L185.2,219.6 L195.1,222.2 L205.2,225.4" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M220.2,166.2 L214.5,167.3 L209,169 L203.7,171.3 L198.7,174.1 L193.8,177.4 L189.2,181.3 L184.8,185.7 L180.6,190.7 L176.7,196.2 L172.9,202.3 L169.4,208.9 L166.1,216 L163,223.7 L160.2,231.9 L157.5,240.7 L155.1,250" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M145,190 L95.8,253.3" style="stroke: var(--warn); stroke-width: 2; fill: none"/>
  <path d="M89,262 L92.1,250.5 L99.4,256.2 Z" style="fill: var(--warn)"/>
  <path d="M145,190 L250.5,178.7" style="stroke: #3f9e63; stroke-width: 2; fill: none"/>
  <path d="M261.4,177.5 L251,183.3 L250,174.1 Z" style="fill: #3f9e63"/>
  <path d="M145,190 L97.8,73.1" style="stroke: var(--accent); stroke-width: 2; fill: none"/>
  <path d="M93.7,62.9 L102.1,71.4 L93.5,74.9 Z" style="fill: var(--accent)"/>
  <path d="M127,145.5 L129.6,145.6 L132.2,145.8 L134.8,146.1 L137.5,146.6 L140.2,147.3 L142.9,148.2 L145.7,149.2 L148.4,150.3 L151.1,151.6 L153.8,153.1 L156.5,154.7 L159.1,156.4" class="ln"/>
  <path d="M145,190 L174,121" style="stroke: var(--ink); stroke-width: 2.6; fill: none"/>
  <path d="M178.6,109.9 L178.6,122.9 L169.3,119 Z" style="fill: var(--ink)"/>
  <circle cx="145" cy="190" r="3.5" fill="var(--ink)"/>
  <text x="80.9" y="278.5" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--warn)">s</text>
  <text x="275.2" y="182.1" text-anchor="middle" class="m" style="font-size: 19px; fill: #3f9e63">t</text>
  <text x="88.1" y="55.2" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--accent)">n</text>
  <text x="183" y="105.5" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--ink)">v</text>
  <text x="142.3" y="140.2" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--ink)">θ</text>
  <path d="M480.4,144.7 L474.6,148 L468.9,151.3 L463.1,154.7 L457.4,158 L451.7,161.3 L445.9,164.7 L440.2,168 L434.5,171.3 L428.7,174.7 L423,178 L417.3,181.3 L411.5,184.7 L405.8,188 L400.1,191.3 L394.3,194.7 L388.6,198 L388.6,198 L396.8,200.3 L405,202.7 L413.2,205 L421.3,207.3 L429.5,209.7 L437.7,212 L445.9,214.3 L454.1,216.7 L462.3,219 L470.5,221.3 L478.7,223.7 L486.9,226 L495.1,228.3 L503.3,230.7 L511.5,233 L519.6,235.3 L519.6,235.3 L525.4,232 L531.1,228.7 L536.9,225.3 L542.6,222 L548.3,218.7 L554.1,215.3 L559.8,212 L565.5,208.7 L571.3,205.3 L577,202 L582.7,198.7 L588.5,195.3 L594.2,192 L599.9,188.7 L605.7,185.3 L611.4,182 L611.4,182 L603.2,179.7 L595,177.3 L586.8,175 L578.7,172.7 L570.5,170.3 L562.3,168 L554.1,165.7 L545.9,163.3 L537.7,161 L529.5,158.7 L521.3,156.3 L513.1,154 L504.9,151.7 L496.7,149.3 L488.5,147 L480.4,144.7 Z" style="fill: var(--accent); fill-opacity: 0.14; stroke: var(--dim); stroke-width: 1.3"/>
  <path d="M457.4,158 L465.6,160.3 L473.8,162.7 L482,165 L490.2,167.3 L498.4,169.7 L506.6,172 L514.8,174.3 L522.9,176.7 L531.1,179 L539.3,181.3 L547.5,183.7 L555.7,186 L563.9,188.3 L572.1,190.7 L580.3,193 L588.5,195.3" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M513.1,154 L507.4,157.3 L501.6,160.7 L495.9,164 L490.2,167.3 L484.4,170.7 L478.7,174 L473,177.3 L467.2,180.7 L461.5,184 L455.8,187.3 L450,190.7 L444.3,194 L438.6,197.3 L432.8,200.7 L427.1,204 L421.3,207.3" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M434.5,171.3 L442.7,173.7 L450.9,176 L459,178.3 L467.2,180.7 L475.4,183 L483.6,185.3 L491.8,187.7 L500,190 L508.2,192.3 L516.4,194.7 L524.6,197 L532.8,199.3 L541,201.7 L549.1,204 L557.3,206.3 L565.5,208.7" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M545.9,163.3 L540.2,166.7 L534.4,170 L528.7,173.3 L522.9,176.7 L517.2,180 L511.5,183.3 L505.7,186.7 L500,190 L494.3,193.3 L488.5,196.7 L482.8,200 L477.1,203.3 L471.3,206.7 L465.6,210 L459.8,213.3 L454.1,216.7" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M411.5,184.7 L419.7,187 L427.9,189.3 L436.1,191.7 L444.3,194 L452.5,196.3 L460.7,198.7 L468.9,201 L477.1,203.3 L485.2,205.7 L493.4,208 L501.6,210.3 L509.8,212.7 L518,215 L526.2,217.3 L534.4,219.7 L542.6,222" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M578.7,172.7 L572.9,176 L567.2,179.3 L561.4,182.7 L555.7,186 L550,189.3 L544.2,192.7 L538.5,196 L532.8,199.3 L527,202.7 L521.3,206 L515.6,209.3 L509.8,212.7 L504.1,216 L498.4,219.3 L492.6,222.7 L486.9,226" style="fill: none; stroke: var(--dim); stroke-width: 1; stroke-opacity: 0.45"/>
  <path d="M500,190 L430.6,230.3" style="stroke: var(--warn); stroke-width: 2; fill: none"/>
  <path d="M421.1,235.8 L428.3,226.3 L433,234.3 Z" style="fill: var(--warn)"/>
  <path d="M500,190 L602.1,219.1" style="stroke: #3f9e63; stroke-width: 2; fill: none"/>
  <path d="M612.6,222.1 L600.8,223.5 L603.3,214.6 Z" style="fill: #3f9e63"/>
  <path d="M500,190 L500,64" style="stroke: var(--accent); stroke-width: 2; fill: none"/>
  <path d="M500,53 L504.6,64 L495.4,64 Z" style="fill: var(--accent)"/>
  <path d="M500,142 L502.3,143 L504.7,144.2 L507,145.5 L509.3,147 L511.5,148.6 L513.8,150.4 L515.9,152.4 L518,154.5 L520.1,156.7 L522,159.1 L523.9,161.5 L525.7,164.1" class="ln"/>
  <path d="M500,190 L552.7,136.9" style="stroke: var(--ink); stroke-width: 2.6; fill: none"/>
  <path d="M561.2,128.3 L556.3,140.4 L549.1,133.3 Z" style="fill: var(--ink)"/>
  <circle cx="500" cy="190" r="3.5" fill="var(--ink)"/>
  <text x="409.7" y="248.5" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--warn)">x</text>
  <text x="625.9" y="231.9" text-anchor="middle" class="m" style="font-size: 19px; fill: #3f9e63">y</text>
  <text x="500" y="44.1" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--accent)">z</text>
  <text x="569.1" y="126.3" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--ink)">v</text>
  <text x="518.3" y="143.3" text-anchor="middle" class="m" style="font-size: 19px; fill: var(--ink)">θ</text>
  <path d="M561.2,128.3 L500,105.1" class="ln dash" style="stroke-width: 1.2"/>
  <circle cx="500" cy="105.1" r="3" style="fill: var(--accent)"/>
  <text x="468" y="111.1" text-anchor="middle" class="m" style="font-size: 17px; fill: var(--accent)"><tspan style="font-style: normal">cos</tspan> θ</text>
  <path d="M286,92 L352,92" style="stroke: var(--dim); stroke-width: 1.6; fill: none"/>
  <path d="M362,92 L352,96.2 L352,87.8 Z" style="fill: var(--dim)"/>
  <path d="M362,126 L296,126" style="stroke: var(--dim); stroke-width: 1.6; fill: none"/>
  <path d="M286,126 L296,121.8 L296,130.2 Z" style="fill: var(--dim)"/>
  <g class="code"><text x="324" y="82" text-anchor="middle" style="font-size: 13px">to_local</text><text x="324" y="147" text-anchor="middle" style="font-size: 13px">to_world</text></g>
  <text x="145" y="300" text-anchor="middle" style="font-size: 13px">World space</text><text x="500" y="300" text-anchor="middle" style="font-size: 13px">Local space</text>
</svg>
<figcaption>The same direction \(v\) in both spaces: \(s\), \(t\) and \(n\) become the \(x\), \(y\) and \(z\) axes.</figcaption>
</figure>

$$
v_\text{local} = (v \cdot s,\; v \cdot t,\; v \cdot n), \qquad
v = s\,v_x + t\,v_y + n\,v_z
$$

This keeps the BSDF code short. For a unit vector, \(\cos\theta = v_z\), and mirror reflection about the normal is \((-v_x, -v_y, v_z)\).

The tangent sets the direction of anisotropic roughness. With texture coordinates, \(s\) follows the texture's \(u\) direction, made perpendicular to the normal, and \(t = n \times s\). Otherwise \(s\) and \(t\) are built from the normal alone ([Duff et al. 2017](https://jcgt.org/published/0006/01/01/)).

## Files

- `src/frame/frame.cuh`

## API

[`Frame`](../api/math.md#api-Frame).

All entries: [Core math API](../api/math.md).
