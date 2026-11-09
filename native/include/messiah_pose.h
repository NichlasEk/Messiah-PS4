#ifndef MESSIAH_POSE_H
#define MESSIAH_POSE_H
/* Original pose math467440/4670e0. Matrix is row-major3x3 followed byXYZ
 * translation, as used by the skeleton consumer4699e0. Finite inputs/results
 * required; zero quaternion rejected. Output unchanged on failure. Aliasing
 * supported by staging, unlike original direct writes. Return0/-1.
 * These primitives do not implement animation blending or complete poses. */
int messiah_pose_quaternion(const float xyzw[4],float matrix[12]);
int messiah_pose_compose(const float local[12],const float parent[12],float out[12]);
/* Original467220 shortest-path quaternion interpolation. Dot products near1
 * use linear weights; no input/output normalization or fraction clamping.
 * Finite extrapolation is supported, zero inputs follow original arithmetic.
 * Output atomic and may alias inputs. Exact x87 trig onx86; fallback elsewhere
 * is not bitwise verified. Return0/-1 for nonfinite input/result. */
int messiah_pose_interpolate(const float a[4],const float b[4],float fraction,float out[4]);
#endif
