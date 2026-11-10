#ifndef MESSIAH_PLAY_CAMERA_H
#define MESSIAH_PLAY_CAMERA_H
/* Prototype framing in world coordinates; angles in degrees, vertical FOV 50.
 * Fit uses 85% of each half viewport. Collision can override the desired fit.
 */
typedef struct {
  double low[3], high[3];
} PlayBounds;
int play_camera_fit(const PlayBounds *bounds, double yaw, double pitch,
                    double aspect, double minimum_distance, double target[3],
                    double *distance);
/* Largest absolute projected coordinate of the bounds, 1 = viewport edge.
 * Infinity means some corner lies behind the near plane. */
double play_camera_extent(const PlayBounds *bounds, const double target[3],
                          double yaw, double pitch, double aspect,
                          double distance);
#endif
