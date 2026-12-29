# D5: Jacobian columns: intrinsics first

**Status:** accepted, 2026-12-28

## Decision

The lens Jacobian's columns are focal, centre, distortion, rotation, translation, for both models. OpenCV's fisheye skew column is dropped.

## Why

- Guided capture and the covariance treat the intrinsics and the board pose as two blocks. In this order each one is contiguous.
- It's already OpenCV's fisheye order, apart from skew, so only the other model's columns need moving.

## Not chosen

- **Pose first,** as in `cv::projectPoints`: also contiguous, and the pose columns would be in the same place for both models, but the intrinsics are what we use most.

## Consequences

- The pose columns start after the intrinsics, at 18 for OpenCV and 8 for fisheye, so code asks for the number of intrinsics.
