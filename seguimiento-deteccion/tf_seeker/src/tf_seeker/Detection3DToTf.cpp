#include "tf_seeker/Detection3DToTf.hpp"

namespace tf_seeker
{
using namespace std::chrono_literals;
using std::placeholders::_1;

Detection3DToTf::Detection3DToTf()
: Node("detection3d_to_tf")
{
  tf_broadcaster_ = std::make_shared<tf2_ros::TransformBroadcaster>(*this);

  detection_sub_ = create_subscription<vision_msgs::msg::Detection3DArray>(
        "detection_3d",
        10,
        std::bind(&Detection3DToTf::detection_callback, this, _1)
  );
}

void
Detection3DToTf::detection_callback(const vision_msgs::msg::Detection3DArray::SharedPtr msg)
{
  if(msg->detections.empty()) {
    return;
  }

  const auto & det = msg->detections[0];
  const auto & pos = det.bbox.center.position;

  transform_.header.stamp = now();
  transform_.header.frame_id = msg->header.frame_id;   // camera_link
  transform_.child_frame_id = "target";

  transform_.transform.translation.x = pos.x;
  transform_.transform.translation.y = pos.y;
  transform_.transform.translation.z = pos.z;

  tf_broadcaster_->sendTransform(transform_);
}

} //  namespace tf_seeker
