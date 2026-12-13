#set page(paper: "a4", margin: 2cm)
#set text(size: 11pt)
#set heading(numbering: "1.")
#set math.equation(numbering: "(1)")

#align(center)[
  #text(size: 16pt, weight: "bold")[CGA4 -- Math Notes]
]

= Task 1: Ground Normals from a Sum of Waves

== Setup

The ground is a height field: every point $p = (x, z)$ on the floor plane has exactly one height
$ y = H(x, z) = sum_i W_i (p), quad W_i (p) = A_i cos(omega_i (p dot d_i)) $
with amplitude $A$, angular frequency $omega$ and normalized direction $d = (d_x, d_z)$.
In code, `Vector2D` stores $(x, z)$, so `d.y` is the $z$ component.

To get the normal we need the slope of the surface in $x$ and in $z$, i.e. the partial
derivatives $H_x = (partial H) / (partial x)$ and $H_z = (partial H) / (partial z)$.

== Derivative of one wave (chain rule)

Write the inner part as $u = omega (d_x x + d_z z)$, so $W = A cos(u)$. Then
$
  (partial W) / (partial x) = (d W) / (d u) dot (partial u) / (partial x)
  = (-A sin(u)) dot (omega d_x)
  = -A omega d_x sin(omega (p dot d))
$
and analogously
$ (partial W) / (partial z) = -A omega d_z sin(omega (p dot d)) . $

*Intuition:* if the wave runs purely along $z$ ($d_x = 0$), walking in $x$ is flat, so
$partial W slash partial x = 0$.

== Sum over all waves

Differentiation is linear, so the derivative of the sum is the sum of the derivatives:
$
  H_x = sum_i -A_i omega_i d_(i,x) sin(omega_i (p dot d_i)), quad
  H_z = sum_i -A_i omega_i d_(i,z) sin(omega_i (p dot d_i))
$

== Tangent vectors

A unit step in $x$ changes the height by $H_x$; a unit step in $z$ changes it by $H_z$.
This gives two vectors lying in the surface:
$ t_x = vec(1, H_x, 0), quad t_z = vec(0, H_z, 1) $

== Cross product

The cross product is perpendicular to both tangents, hence to the surface:
$
  t_x times t_z
  = vec(H_x dot 1 - 0 dot H_z, 0 dot 0 - 1 dot 1, 1 dot H_z - H_x dot 0)
  = vec(H_x, -1, H_z)
$

Its $y$ component is $-1$, i.e. it points _into_ the ground. Negating flips it upwards:
$ n = -(t_x times t_z) = vec(-H_x, 1, -H_z) $

*Check:* $n dot t_x = -H_x + H_x = 0$ and $n dot t_z = H_z - H_z = 0$. #sym.checkmark

== Normalization

Lighting needs unit normals:
$ hat(n) = 1 / sqrt(H_x^2 + 1 + H_z^2) vec(-H_x, 1, -H_z) $
Since the $y$ component is always $1$, the length is never zero.

== Worked example

Single wave $A = 0.7$, $omega = 0.2$, $d = (1, 0)$ at $x approx 7.85$, where
$omega x = pi slash 2$ and thus $sin = 1$:
$ H_x = -0.7 dot 0.2 dot 1 dot 1 = -0.14, quad H_z = 0 $
$ n = vec(0.14, 1, 0), quad hat(n) approx vec(0.139, 0.990, 0) $
The ground slopes down in $+x$, and the normal leans towards $+x$ (downhill), as expected.

== Summary

+ Slope per wave via chain rule: $-A omega d sin(omega (p dot d))$.
+ Sum over all waves to get $H_x$ and $H_z$.
+ Tangents $(1, H_x, 0)$ and $(0, H_z, 1)$.
+ Cross product, negated: $(-H_x, 1, -H_z)$.
+ Normalize.

#pagebreak()

= Task 2: Sandworm Displacement

== Idea

An invisible sphere with center $c = (c_x, c_y, c_z)$ and radius $r$ moves below the ground.
Wherever the top of the sphere is higher than the ground, the vertex is pushed up onto the
sphere's surface. Everything is computed per vertex in the vertex shader.

== Height of the sphere's top

All points on the sphere satisfy
$ (x - c_x)^2 + (y - c_y)^2 + (z - c_z)^2 = r^2 . $
For a ground vertex we know $x$ and $z$ and want $y$. Define the squared _horizontal_
distance (xz only) between vertex and center:
$ "dist"^2 = (x - c_x)^2 + (z - c_z)^2 $
Solving the sphere equation for $y$:
$
  (y - c_y)^2 = r^2 - "dist"^2
  quad => quad y = c_y plus.minus sqrt(r^2 - "dist"^2)
$

- The $+$ root is the *upper* half of the sphere, the one pushing sand up:
  $ y_"sphere" = c_y + sqrt(r^2 - "dist"^2) $
- It only exists if $"dist"^2 < r^2$; otherwise the vertex is not above the sphere
  (negative root argument).

*Intuition:* seen from above, the sphere covers a disc of radius $r$. In the center of the
disc ($"dist" = 0$) the top is highest, $c_y + r$; at the rim ($"dist" = r$) it drops to $c_y$.

== Displacement rule

With $y_"ground"$ the vertex height that already contains the waves of Task 1:
$
  y_"new" = cases(
    y_"sphere" & "if" "dist"^2 < r^2 "and" y_"sphere" > y_"ground",
    y_"ground" & "otherwise"
  )
$

In GLSL, $"dist"^2$ is `dot(diff, diff)` with `diff = pos.xz - c.xz`. Comparing squared
values avoids an unnecessary `sqrt`.

== Normal of a displaced vertex

On a sphere the normal always points from the center to the surface point:
$ n = (p_"new" - c) / norm(p_"new" - c), quad p_"new" = (x, y_"sphere", z) $
Since $p_"new"$ lies on the sphere, $norm(p_"new" - c) = r$. Vertices that were not moved keep
their wave normal from Task 1.

*Why radial?* The sphere is the level set $f(p) = norm(p - c)^2 - r^2 = 0$. Its gradient
$nabla f = 2 (p - c)$ is perpendicular to the surface, and normalizing removes the factor 2.

== Path of the sphere

A circle of radius $R$ in the xz-plane, traversed with angular speed $omega$:
$ c(t) = vec(R cos(omega t), c_y, R sin(omega t)) $

Choosing the parameters:
- The ground spans $x, z in [-50, 50]$ with $257 times 257$ vertices, i.e. a spacing of about
  $0.4$. A radius $r approx 3 dots 5$ gives enough vertices for a round bump.
- The waves reach at most $sum_i A_i = 0.1 + 0.3 + 0.7 + 0.5 + 0.3 = 1.9$. For the top to poke
  out everywhere, $c_y + r > 1.9$, e.g. $r = 4$, $c_y = -1.5$ gives a top at $2.5$.
  A lower $c_y$ only breaks through in the dune valleys.

== Worked example

Sphere $c = (0, -1.5, 0)$, $r = 4$; vertex at $(x, z) = (2, 1)$ with $y_"ground" = 0.8$:
$ "dist"^2 = 2^2 + 1^2 = 5 < 16 = r^2 #sym.checkmark $
$ y_"sphere" = -1.5 + sqrt(16 - 5) = -1.5 + sqrt(11) approx 1.817 > 0.8 #sym.checkmark $
So the vertex moves to $p_"new" = (2, 1.817, 1)$ with normal
$ n = (p_"new" - c) / r = vec(2, 3.317, 1) / 4 approx vec(0.5, 0.829, 0.25) $
It tilts towards $+x$ and $+z$, i.e. away from the sphere's center, as expected.

== Summary

+ Horizontal squared distance $"dist"^2 = (x - c_x)^2 + (z - c_z)^2$.
+ If $"dist"^2 < r^2$: $y_"sphere" = c_y + sqrt(r^2 - "dist"^2)$.
+ If $y_"sphere" > y_"ground"$: move vertex up, normal $= "normalize"(p_"new" - c)$.
+ Move $c$ along $c(t)$ every frame (uniform).

#pagebreak()

= Task 2 (Alternative): Sandworm from Gaussian Bumps

== Idea

The single sphere gives a round bump with a sharp crease where it meets the sand: the sphere
leaves the ground at a steep angle, so slope and normal jump. Instead we build the worm from
$N$ soft *Gaussian bumps* placed along the path, head to tail, and *add* their heights to the
ground:
$ y_"new" = y_"ground" + b(p), quad b(p) = sum_(i=0)^(N-1) g_i (p) $
Neighbouring bumps overlap and blend into one smooth body. A Gaussian is smooth everywhere,
so there is no edge and no crease, and the triangles of the grid stop showing.

Work split (as suggested in the assignment): the CPU moves the $N$ bump centers every frame and
uploads them as uniforms; the vertex shader computes the displacement and the normal per vertex.

== One Gaussian bump

For a center $c = (c_x, c_z)$, amplitude $A$ and width $sigma$:
$ g(p) = A exp(-norm(p - c)^2 / sigma^2), quad norm(p - c)^2 = (x - c_x)^2 + (z - c_z)^2 $

#table(
  columns: 3,
  stroke: 0.5pt,
  inset: 6pt,
  [*Distance* $norm(p - c)$], [$g(p) slash A$], [*Meaning*],
  [$0$], [$1$], [top of the bump, height $A$],
  [$sigma$], [$e^(-1) approx 0.37$], [$sigma$ sets the width],
  [$2 sigma$], [$e^(-4) approx 0.018$], [almost flat],
  [$3 sigma$], [$e^(-9) approx 0.0001$], [negligible -> can be skipped],
)

So in the shader, bumps with $"dist"^2 > 9 sigma^2$ can be skipped. As for the sphere,
comparing squared distances avoids a `sqrt`.

== Gradient of one bump (chain rule)

We need the slope of $g$ in $x$ and in $z$: how much does the height change for a tiny step in
$x$ while $z$ stays fixed (and vice versa)?

=== Step 1: peel the function into layers

$g$ is a function of a function of a function:
$
  underbrace(q = (x - c_x)^2 + (z - c_z)^2, "squared distance")
  quad -> quad
  underbrace(u = -q / sigma^2, "scaled, negated")
  quad -> quad
  underbrace(g = A e^u, "bump height")
$

=== Step 2: differentiate every layer on its own

- Outer: $(d g) / (d u) = A e^u$, since $e^u$ is its own derivative.
- Middle: $(d u) / (d q) = -1 / sigma^2$, since $sigma$ is a constant.
- Inner: $(partial q) / (partial x) = 2 (x - c_x) dot 1 + 0 = 2 (x - c_x)$. The square gives
  $2(dots)$ times the inner derivative $1$; the $z$ term does not depend on $x$ and drops out.

=== Step 3: chain rule, multiply the layers

$
  (partial g) / (partial x)
  = underbrace(A e^u, (d g) / (d u))
  dot underbrace((-1 / sigma^2), (d u) / (d q))
  dot underbrace(2 (x - c_x), (partial q) / (partial x))
  = -2 / sigma^2 (x - c_x) dot underbrace(A e^u, = g(p))
$

=== Step 4: recognise $g$ again

The last factor $A e^u$ is the bump height itself, so
$
  (partial g) / (partial x) = -2 / sigma^2 (x - c_x) g(p), quad
  (partial g) / (partial z) = -2 / sigma^2 (z - c_z) g(p)
$
($z$ works identically with the roles of $x$ and $z$ swapped.) As one vector:
$ nabla g = vec((partial g) / (partial x), (partial g) / (partial z)) = -2 / sigma^2 (p - c) g(p) $

*Consequence for the code:* compute `g = A * exp(-q / sigma2)` once and reuse it for the
slope. One `exp` per bump gives both height and gradient.

=== Sanity checks

- *Direction:* $(p - c)$ points from the center outwards; with the minus sign, $nabla g$ points
  _towards_ the center, i.e. uphill. A gradient always points in the direction of steepest
  ascent. #sym.checkmark
- *Top* ($p = c$): $p - c = 0$, so the slope is $0$; the peak is flat. #sym.checkmark
- *Far away:* $g -> 0$ faster than $norm(p - c)$ grows, so the slope goes to $0$. #sym.checkmark
- *Steepest point:* with $d = norm(p - c)$ the slope magnitude is
  $f(d) = 2 A / sigma^2 dot d e^(-d^2 slash sigma^2)$. Setting the derivative to zero:
  $
    f'(d) = 2 A / sigma^2 e^(-d^2 slash sigma^2) (1 - (2 d^2) / sigma^2) = 0
    quad => quad d = sigma / sqrt(2)
  $
  The flank is steepest at $d = sigma slash sqrt(2)$, with slope
  $f(sigma slash sqrt(2)) = sqrt(2) e^(-1 slash 2) A / sigma approx 0.86 A / sigma$.
  So the ratio $A slash sigma$ controls how steep the worm looks.

=== Sum over all bumps

Differentiation is linear: the derivative of a sum is the sum of the derivatives. Hence
$
  b = sum_i g_i quad => quad
  nabla b = (b_x, b_z) = sum_i nabla g_i = sum_i -2 / sigma_i^2 (p - c_i) g_i (p)
$
This is why the shader can accumulate `b += g` and `gradB += ...` in the same loop.

== Normal of the displaced ground

=== Tangents and cross product

The new surface is $y = H(x, z) + b(x, z)$ (dunes plus worm). Its slopes are the sums of the
slopes (linearity again):
$ (partial y) / (partial x) = H_x + b_x, quad (partial y) / (partial z) = H_z + b_z $
Exactly as in Task 1, the two tangents are
$ t_x = vec(1, H_x + b_x, 0), quad t_z = vec(0, H_z + b_z, 1) $
and the negated cross product gives the (unnormalized) normal
$ n = -(t_x times t_z) = vec(-(H_x + b_x), 1, -(H_z + b_z)) $
It is the Task 1 formula with $H_x$ replaced by $H_x + b_x$.

=== Why not simply add the normals?

Slopes add, normals do not. In 2D: dunes with slope $1$ plus a worm flank with slope $1$ give
slope $2$, i.e. $n prop (-2, 1)$, normalized $(-0.894, 0.447)$. Both single surfaces have the
normal $(-0.707, 0.707)$; averaging (or adding and normalizing) them gives $(-0.707, 0.707)$
again, which belongs to slope $1$, far too flat. So we have to go through the slopes.

=== Recovering $H_x, H_z$ from the wave normal

The vertex shader has no $H_x, H_z$. It only gets the _finished, normalized_ wave normal
`aNormal` from Task 1:
$ n_"ground" = 1 / L vec(-H_x, 1, -H_z), quad L = sqrt(H_x^2 + 1 + H_z^2) $
Divide the $x$ and $z$ components by the $y$ component; the unknown length $L$ cancels:
$
  n_x / n_y = (-H_x slash L) / (1 slash L) = -H_x
  quad => quad H_x = -n_x / n_y, quad H_z = -n_z / n_y
$
This is safe: $n_y = 1 slash L > 0$ always, because the unnormalized $y$ component is exactly
$1$ for any height field. There is no need to evaluate the waves again in the shader: the slope
information is already stored in the normal and we only unpack it.

Vertices with $b = 0$ (far from the worm) keep `aNormal` unchanged.

== Placing the bumps along the path (CPU)

We use a closed curve with an angle-dependent radius instead of a circle:
$ r(theta) = R + a_1 sin(3 theta) + a_2 cos(2 theta + phi) $
- Integer frequencies -> $r(theta)$ repeats every $2 pi$, the path closes smoothly.
- $a_1 + a_2 < R$ -> $r(theta) > 0$, every ray from the origin hits the curve once, so it never
  crosses itself.

The head moves with angular speed $omega$; the body covers a fixed angle $Theta$ behind it:
$
  theta_i = omega t - i Delta theta, quad Delta theta = Theta / (N - 1), quad
  c_i = r(theta_i) vec(cos theta_i, sin theta_i)
$
Fixing $Theta$ (not $Delta theta$) keeps the worm length constant when $N$ changes; more bumps
only make it denser. Body length $approx Theta dot r approx 0.9 dot 20 = 18$.

== Taper and diving

With $s = i slash (N - 1)$ ($0$ = head, $1$ = tail), interpolate linearly:
$ h_i = h_"head" + (h_"tail" - h_"head") s, quad sigma_i = sigma_"head" + (sigma_"tail" - sigma_"head") s $
Diving: each bump uses its _own_ angle, so the up and down motion travels along the body
(the head surfaces first, the tail follows):
$ h_i <- h_i dot (0.3 + 0.7 dot (1/2 + 1/2 sin(3 theta_i))) $
The factor stays in $[0.3, 1]$, so the worm never disappears completely.

== Overlap: choosing the amplitude

=== The problem

The bumps are $Delta approx 0.6$ apart but $sigma approx 2.5$ wide, so at every point on the
body several bumps overlap and their heights *add up*. If every bump had height $h$, the worm
would be several times too tall. We need the amplitude $A$ per bump that gives a total height
of $h$.

=== Step 1: set up the sum

Look at a point on the body's center line and assume the body is locally straight with constant
$A, sigma$. The bumps sit at distances $0, plus.minus Delta, plus.minus 2 Delta, dots$ from it:
$ b = sum_(k = -infinity)^infinity A e^(-(k Delta)^2 slash sigma^2) $

=== Step 2: approximate the sum by an integral

Multiply every term by $Delta$: each term becomes the area of a thin rectangle of width $Delta$
under the curve $f(x) = A e^(-x^2 slash sigma^2)$. Their total is a Riemann sum, which is
approximately the area under the curve:
$
  sum_k f(k Delta) dot Delta approx integral_(-infinity)^infinity f(x) dif x
  quad => quad
  sum_k f(k Delta) approx 1 / Delta integral_(-infinity)^infinity f(x) dif x
$
This is accurate if the rectangles are narrow compared to the width of the curve, i.e.
$Delta lt.tilde sigma$ (made precise below).

=== Step 3: the Gaussian integral

Known result: $integral_(-infinity)^infinity e^(-x^2) dif x = sqrt(pi)$.

#block(inset: (left: 1em))[
  _Why $sqrt(pi)$?_ Call the integral $I$ and square it. Two copies with different variables form
  a 2D integral, which is easy in polar coordinates ($x^2 + y^2 = r^2$, $dif x dif y = r dif r dif phi$):
  $
    I^2 = integral integral e^(-(x^2 + y^2)) dif x dif y
    = integral_0^(2 pi) integral_0^infinity e^(-r^2) r dif r dif phi
    = 2 pi dot [-1/2 e^(-r^2)]_0^infinity = 2 pi dot 1/2 = pi
  $
  The extra factor $r$ makes the inner integral solvable by substitution.
]

Our Gaussian has width $sigma$. Substitute $x = sigma u$, $dif x = sigma dif u$:
$
  integral_(-infinity)^infinity e^(-x^2 slash sigma^2) dif x
  = integral_(-infinity)^infinity e^(-u^2) sigma dif u = sigma sqrt(pi)
$
*Intuition:* a twice as wide bump has twice the area.

=== Step 4: solve for $A$

Putting steps 1 to 3 together:
$ b approx 1 / Delta dot A sigma sqrt(pi) = (A sigma sqrt(pi)) / Delta $
We want $b = h$, so
$ A = h Delta / (sigma sqrt(pi)) $
The factor $sigma sqrt(pi) slash Delta$ is the "effective number of overlapping bumps".
In the code each bump uses its own values: $A_i = h_i Delta_i slash (sigma_i sqrt(pi))$, with
$Delta_i = norm(c_i - c_(i-1))$ the actual distance to the previous bump (for $i = 0$:
$Delta_0 approx r(theta_0) Delta theta$, the arc length of one angle step). Using the measured
$Delta_i$ instead of a constant compensates for the path being faster where $r(theta)$ is large.

=== Cross-section of the body

At a sideways distance $d$ from the center line, every term gets the same extra factor
$e^(-d^2 slash sigma^2)$ (the squared distance splits into "along" and "across" parts):
$ b(d) = sum_k A e^(-((k Delta)^2 + d^2) slash sigma^2) = e^(-d^2 slash sigma^2) dot b(0) approx h e^(-d^2 slash sigma^2) $
So the worm's cross-section is itself a Gaussian with height $h$ and width $sigma$:
$sigma$ directly is the body's thickness parameter.

=== How accurate? (smoothness condition)

The sum is not exactly constant along the body: between two bumps it is slightly lower than on
top of one, which shows up as "beads". The Poisson summation formula gives the exact size of
this ripple relative to $h$:
$ "ripple" approx 2 e^(-pi^2 sigma^2 slash Delta^2) $

#table(
  columns: 3,
  stroke: 0.5pt,
  inset: 6pt,
  [$sigma slash Delta$], [*Ripple*], [*Look*],
  [$0.5$], [$2 e^(-2.47) approx 17 %$], [clearly visible beads],
  [$1$], [$2 e^(-9.87) approx 0.01 %$], [smooth],
  [$4$], [$approx 0$], [smooth],
)

So $Delta lt.tilde sigma$ is enough. With $N = 30$, $Theta = 0.9$, $r approx 20$:
$Delta approx 0.62$ and $sigma in [1.2, 2.5]$, i.e. $sigma slash Delta >= 2$. #sym.checkmark

*Ends of the worm:* at the head and tail only half of the row exists, so the height drops to
about $h slash 2$ at the last center and fades out over roughly $sigma$. The body gets rounded
ends for free.

== Data passed to the shader

Per bump one `vec3` and one `float`:
- `uWormPoint[i] = (c_x, A_i, c_z)`: the unused $y$ slot carries the amplitude.
- `uWormWidth[i] = sigma_i`.
$N$ must be the same constant in C++ and GLSL. $N = 30$ needs $30 dot (4 + 4) = 240$ uniform
components (arrays are padded to `vec4`), well below the guaranteed minimum of $1024$.

== Worked example

*Single bump:* $c = (0, 0)$, $A = 1$, $sigma = 2$; flat ground ($H_x = H_z = 0$), vertex at
$p = (1, 1)$:
$ q = 1^2 + 1^2 = 2 < 9 dot 4 = 36 #sym.checkmark, quad g = e^(-2 slash 4) = e^(-0.5) approx 0.607 $
$ nabla g = -2 / 4 dot vec(1, 1) dot 0.607 approx vec(-0.303, -0.303) $
$ n = "normalize" vec(0.303, 1, 0.303) = 1 / 1.088 vec(0.303, 1, 0.303) approx vec(0.279, 0.919, 0.279) $
The vertex is lifted by $0.607$ and its normal tilts towards $+x$, $+z$, away from the center
(downhill), as expected.

*Amplitude:* head with $h = 2.5$, $sigma = 2.5$, $Delta = 0.62$:
$ A = 2.5 dot 0.62 / (2.5 dot 1.772) approx 0.35 $
About $sigma sqrt(pi) slash Delta approx 7$ bumps overlap, and $7 dot 0.35 approx 2.5$. #sym.checkmark

== Summary

*CPU, every frame (`sceneUpdate`):*
+ $theta_i = omega t - i Delta theta$, center $c_i = r(theta_i) (cos theta_i, sin theta_i)$.
+ Taper and dive: $h_i$, $sigma_i$.
+ Amplitude $A_i = h_i Delta_i slash (sigma_i sqrt(pi))$.
+ Upload $(c_x, A_i, c_z)$ and $sigma_i$ as uniform arrays.

*Vertex shader, per ground vertex:*
+ For each bump: $q = norm(p - c_i)^2$; skip if $q > 9 sigma_i^2$.
+ $g = A_i e^(-q slash sigma_i^2)$; $b += g$; $nabla b += -2 slash sigma_i^2 (p - c_i) g$.
+ If $b > 0$: $y += b$, $H_x = -n_x slash n_y$, $H_z = -n_z slash n_y$,
  $n = "normalize"(-(H_x + b_x), 1, -(H_z + b_z))$.

#pagebreak()

= Task 3: Blinn-Phong Illumination (Directional Light)

== Idea

The colour of each fragment (pixel) is the sum of four terms:
$
  I = underbrace(k_e, "emission") + underbrace(I_"amb", "ambient")
  + underbrace(I_"diff", "diffuse") + underbrace(I_"spec", "specular")
$
The material provides $k_e, k_a, k_d, k_s$ and the shininess $alpha$ (from the `.mtl` file:
`Ke, Ka, Kd, Ks, Ns`). The light provides the colours $L_a, L_d, L_s$ (our day/night values).

All colour products are *component-wise* (per RGB channel), written $dot.o$:
$ (a_r, a_g, a_b) dot.o (b_r, b_g, b_b) = (a_r b_r, a_g b_g, a_b b_b) $

== Vectors

All vectors are in world space and have length 1:

#table(
  columns: 3,
  stroke: 0.5pt,
  inset: 6pt,
  [*Vector*], [*Meaning*], [*Formula*],
  [$n$], [surface normal], [$"normalize"(n_"interp")$],
  [$l$], [direction *to* the light], [$"normalize"(-d_"light")$],
  [$v$], [direction *to* the eye], [$"normalize"(p_"cam" - p_"frag")$],
  [$h$], [half vector between $l$ and $v$], [$"normalize"(l + v)$],
)

- A directional light (sun/moon) is infinitely far away, so $l$ is the same for every
  fragment. $d_"light"$ is the direction the light *travels*, hence the minus sign.
- The normal must be normalized again in the fragment shader: interpolating between the
  three vertex normals of a triangle shortens the vector.

== The dot product as a cosine

For unit vectors $a, b$ with angle $theta$ between them:
$ a dot b = norm(a) norm(b) cos theta = cos theta $
This is the core of the whole lighting model: it measures how well two directions line up.

== Ambient

$ I_"amb" = L_a dot.o k_d $
A constant base brightness that approximates indirect light bouncing around the scene.
It does not depend on any direction, so it is the same on every slope.

*Note:* the model specifies $k_a = (1, 1, 1)$ for all materials, which would add the same flat
grey to everything. We use $k_d$ instead, so shadowed sand keeps its orange hue.

== Diffuse (Lambert)

$ I_"diff" = L_d dot.o k_d dot max(n dot l, 0) $

A beam of light hitting a surface at an angle spreads over a larger area, so each point
receives less energy, proportional to $cos theta = n dot l$:

#table(
  columns: 3,
  stroke: 0.5pt,
  inset: 6pt,
  [*Situation*], [$theta$], [$n dot l$],
  [surface faces the light], [$0 degree$], [$1$ (full brightness)],
  [light at an angle], [$60 degree$], [$0.5$],
  [light grazes the surface], [$90 degree$], [$0$],
  [surface faces away], [$> 90 degree$], [$< 0 -> "clamped to" 0$],
)

Without $max(dots, 0)$, back-facing surfaces would receive _negative_ light.

== Specular (Blinn)

$ I_"spec" = L_s dot.o k_s dot max(n dot h, 0)^alpha quad "(only if" n dot l > 0")" $

A highlight appears where the light is reflected straight into the eye. That is the case
when the half vector $h$ lines up with the normal $n$.

*Phong vs. Blinn:* Phong uses the reflection vector $r = 2(n dot l) n - l$ and computes
$(r dot v)^alpha$. Blinn replaces this with $(n dot h)^alpha$: no reflection vector is needed,
and there are no artefacts when the angle between $r$ and $v$ exceeds $90 degree$.
The highlight comes out slightly larger, since the angle between $n$ and $h$ is
smaller than the one between $r$ and $v$.

The condition $n dot l > 0$ prevents highlights on surfaces the light cannot reach.

=== The shininess exponent $alpha$

Raising a value below $1$ to a high power makes it drop off fast. A large $alpha$ therefore
gives a small, sharp highlight:

#table(
  columns: 3,
  stroke: 0.5pt,
  inset: 6pt,
  [$n dot h$], [$alpha = 8$ (sand)], [$alpha = 250$ (metal)],
  [$1.00$], [$1.00$], [$1.00$],
  [$0.99$], [$0.92$], [$0.08$],
  [$0.95$], [$0.66$], [$approx 0$],
)

Sand ($alpha = 8$) shows a broad, soft sheen, metal ($alpha = 250$) only a tiny bright dot.

== Emission

$ I_"emit" = k_e $
Added independently of any light. The headlights ($k_e = (1,1,1)$) and the strobe
($k_e = (1,0,0)$) therefore glow even in complete darkness.

== Full model

$
  I = k_e + L_a dot.o k_d + L_d dot.o k_d dot max(n dot l, 0)
  + L_s dot.o k_s dot max(n dot h, 0)^alpha
$
The result is clamped to $[0, 1]$ per channel when written to the screen.

== Worked example: sand at night

Moon: $d_"light" = (0.6, -0.4, 0.5)$, $L_a = (0.18, 0.18, 0.30)$, $L_d = (0.45, 0.50, 0.75)$,
$L_s = (0.50, 0.50, 0.65)$. Sand: $k_d = (0.72, 0.42, 0.18)$, $k_s = (0.06, 0.045, 0.03)$,
$alpha = 8$. Flat ground $n = (0, 1, 0)$, camera straight above, $v = (0, 1, 0)$.

*Vectors:*
$
  norm(d_"light") = sqrt(0.36 + 0.16 + 0.25) approx 0.878
  quad => quad l = (-d_"light") / 0.878 approx (-0.684, 0.456, -0.570)
$
$ n dot l = 0.456 quad (theta approx 63 degree) $
$ h = "normalize"(l + v) = "normalize"(-0.684, 1.456, -0.570) approx (-0.401, 0.853, -0.334) $
$ n dot h = 0.853, quad 0.853^8 approx 0.280 $

*Terms:*
$ I_"amb" = (0.18 dot 0.72, 0.18 dot 0.42, 0.30 dot 0.18) approx (0.130, 0.076, 0.054) $
$ I_"diff" = (0.45 dot 0.72, 0.50 dot 0.42, 0.75 dot 0.18) dot 0.456 approx (0.148, 0.096, 0.062) $
$ I_"spec" = (0.50 dot 0.06, 0.50 dot 0.045, 0.65 dot 0.03) dot 0.280 approx (0.008, 0.006, 0.005) $

*Sum:*
$ I approx (0.286, 0.178, 0.121) quad -> quad "RGB" approx (73, 45, 31) $
A dark, slightly cool brown. Diffuse and ambient contribute about equally on flat ground.
A slope facing the moon ($n dot l -> 1$) gets roughly twice the diffuse part, a slope facing
away only the ambient part. That difference is what makes the dunes visible.

== Why the ornithopter needs specular light

Its diffuse colours are tiny ($k_d approx 0.02 dots 0.30$). Both ambient and diffuse are
multiplied by $k_d$, so they stay close to black for any reasonable light. Its $k_s$
($0.3 dots 0.6$) is much larger, so it becomes visible mainly through its highlights,
just like dark metal in reality.

== Summary

+ Compute $n, l, v, h$ (normalized, world space).
+ Ambient: $L_a dot.o k_d$.
+ Diffuse: $L_d dot.o k_d dot max(n dot l, 0)$.
+ Specular: $L_s dot.o k_s dot max(n dot h, 0)^alpha$, only if $n dot l > 0$.
+ Add emission $k_e$ and sum everything up.
+ Day/night: same formula, only $l$, $L_a$, $L_d$, $L_s$ and the clear colour change.
