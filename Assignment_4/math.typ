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
