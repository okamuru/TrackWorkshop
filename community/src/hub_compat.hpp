static constexpr std::string_view hubSurfaces[][2]={{R"TW(<?xml version='1.0' encoding='utf-8'?>
<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0" constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" mesh_2_name="stock_drive.mesh">
  <sfx_datas>
    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">
      <sfx_layers>
        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />
      </sfx_layers>
    </sfx_data>
  </sfx_datas>
  <surfaces>
    <surface orientation="0" rotation="0" shape="3" trans_type="1">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="1" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="2" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="3" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="4" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="5" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
  </surfaces>
  <buoyancy_surfaces>
    <surface orientation="0" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="1" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="2" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="3" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="4" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="5" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
  </buoyancy_surfaces>
  <logic_nodes>
    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">
      <position x="0" y="1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">
      <position x="0" y="-1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">
      <position x="0" y="0" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">
      <position x="0" y="1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">
      <position x="0" y="0" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">
      <position x="0" y="-1" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length; 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction impulse,21 torque API failures. Bool9 torque island allocated (not proof of external engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), bool 13 insufficient take-up.">
      <position x="0" y="-1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">
      <position x="0" y="0" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on both sides. Zero returns to neutral.">
      <position x="0" y="1" z="-1" />
    </logic_node>
  </logic_nodes>
  <voxels>
    <voxel flags="1" physics_shape="0">
      <position />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="-1" />
    </voxel>
  </voxels>
  <voxel_min x="0" y="-1" z="-1" />
  <voxel_max x="0" y="1" z="1" />
  <voxel_physics_min x="0" y="0" z="0" />
  <voxel_physics_max x="0" y="0" z="0" />
  <bb_physics_min x="0" y="0" z="0" />
  <bb_physics_max x="0" y="0" z="0" />
  <constraint_pos_parent x="0" y="0" z="0" />
  <constraint_pos_child x="0" y="0" z="0" />
  <tooltip_properties short_description="Custom track / 履帯設計" description="Pipe at axle (+X). Mirror along X. Option+click drive hub in Track Tuner, then confirm before spawning." />
</definition>)TW",R"TW(<?xml version='1.0' encoding='utf-8'?>
<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0" constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" mesh_2_name="stock_drive.mesh">
  <sfx_datas>
    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">
      <sfx_layers>
        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />
      </sfx_layers>
    </sfx_data>
  </sfx_datas>
  <surfaces>
    <surface orientation="0" rotation="0" shape="3" trans_type="1">
      <position x="0" y="0" z="0" />
    </surface>
  </surfaces>
  <buoyancy_surfaces>
    <surface orientation="0" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="1" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="2" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="3" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="4" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="5" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
  </buoyancy_surfaces>
  <logic_nodes>
    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">
      <position x="0" y="1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">
      <position x="0" y="-1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">
      <position x="0" y="0" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">
      <position x="0" y="1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">
      <position x="0" y="0" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">
      <position x="0" y="-1" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length; 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction impulse,21 torque API failures. Bool9 torque island allocated (not proof of external engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), bool 13 insufficient take-up.">
      <position x="0" y="-1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">
      <position x="0" y="0" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on both sides. Zero returns to neutral.">
      <position x="0" y="1" z="-1" />
    </logic_node>
  </logic_nodes>
  <voxels>
    <voxel flags="1" physics_shape="0">
      <position />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="-1" />
    </voxel>
  </voxels>
  <voxel_min x="0" y="-1" z="-1" />
  <voxel_max x="0" y="1" z="1" />
  <voxel_physics_min x="0" y="0" z="0" />
  <voxel_physics_max x="0" y="0" z="0" />
  <bb_physics_min x="0" y="0" z="0" />
  <bb_physics_max x="0" y="0" z="0" />
  <constraint_pos_parent x="0" y="0" z="0" />
  <constraint_pos_child x="0" y="0" z="0" />
  <tooltip_properties short_description="Custom track / 履帯設計" description="Pipe at axle (+X). Mirror along X. Option+click drive hub in Track Tuner, then confirm before spawning." />
</definition>)TW"},{R"TW(<?xml version='1.0' encoding='utf-8'?>
<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0" constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" mesh_2_name="stock_drive.mesh">
  <sfx_datas>
    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">
      <sfx_layers>
        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />
      </sfx_layers>
    </sfx_data>
  </sfx_datas>
  <surfaces>
    <surface orientation="0" rotation="0" shape="3" trans_type="1">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="1" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="2" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="3" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="4" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="5" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
  </surfaces>
  <buoyancy_surfaces>
    <surface orientation="0" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="1" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="2" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="3" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="4" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="5" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
  </buoyancy_surfaces>
  <logic_nodes>
    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">
      <position x="0" y="1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">
      <position x="0" y="-1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">
      <position x="0" y="0" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">
      <position x="0" y="1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">
      <position x="0" y="0" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">
      <position x="0" y="-1" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length; 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction impulse,21 torque API failures. Bool9 torque island allocated (not proof of external engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), bool 13 insufficient take-up.">
      <position x="0" y="-1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">
      <position x="0" y="0" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on both sides. Zero returns to neutral.">
      <position x="0" y="1" z="-1" />
    </logic_node>
  </logic_nodes>
  <voxels>
    <voxel flags="1" physics_shape="0">
      <position />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="-1" />
    </voxel>
  </voxels>
  <voxel_min x="0" y="-1" z="-1" />
  <voxel_max x="0" y="1" z="1" />
  <voxel_physics_min x="0" y="0" z="0" />
  <voxel_physics_max x="0" y="0" z="0" />
  <bb_physics_min x="0" y="0" z="0" />
  <bb_physics_max x="0" y="0" z="0" />
  <constraint_pos_parent x="0" y="0" z="0" />
  <constraint_pos_child x="0" y="0" z="0" />
  <tooltip_properties short_description="Custom track / 履帯設計" description="Blue arc: forward rotation. Top arrow: front (+Z). Pipe: +X. Mirror across X. Press F7 to edit. / 青い弧は正転、上の矢印は前方。F7で履帯を編集。" />
</definition>)TW",R"TW(<?xml version='1.0' encoding='utf-8'?>
<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0" constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" mesh_2_name="stock_drive.mesh">
  <sfx_datas>
    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">
      <sfx_layers>
        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />
      </sfx_layers>
    </sfx_data>
  </sfx_datas>
  <surfaces>
    <surface orientation="0" rotation="0" shape="3" trans_type="1">
      <position x="0" y="0" z="0" />
    </surface>
  </surfaces>
  <buoyancy_surfaces>
    <surface orientation="0" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="1" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="2" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="3" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="4" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
    <surface orientation="5" rotation="0" shape="1" trans_type="0">
      <position x="0" y="0" z="0" />
    </surface>
  </buoyancy_surfaces>
  <logic_nodes>
    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">
      <position x="0" y="1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">
      <position x="0" y="-1" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">
      <position x="0" y="0" z="1" />
    </logic_node>
    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">
      <position x="0" y="1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">
      <position x="0" y="0" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">
      <position x="0" y="-1" z="-1" />
    </logic_node>
    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length; 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction impulse,21 torque API failures. Bool9 torque island allocated (not proof of external engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), bool 13 insufficient take-up.">
      <position x="0" y="-1" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">
      <position x="0" y="0" z="0" />
    </logic_node>
    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on both sides. Zero returns to neutral.">
      <position x="0" y="1" z="-1" />
    </logic_node>
  </logic_nodes>
  <voxels>
    <voxel flags="1" physics_shape="0">
      <position />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="0" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="-1" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="-1" z="0" />
    </voxel>
    <voxel flags="2">
      <position x="0" y="1" z="-1" />
    </voxel>
  </voxels>
  <voxel_min x="0" y="-1" z="-1" />
  <voxel_max x="0" y="1" z="1" />
  <voxel_physics_min x="0" y="0" z="0" />
  <voxel_physics_max x="0" y="0" z="0" />
  <bb_physics_min x="0" y="0" z="0" />
  <bb_physics_max x="0" y="0" z="0" />
  <constraint_pos_parent x="0" y="0" z="0" />
  <constraint_pos_child x="0" y="0" z="0" />
  <tooltip_properties short_description="Custom track / 履帯設計" description="Blue arc: forward rotation. Top arrow: front (+Z). Pipe: +X. Mirror across X. Press F7 to edit. / 青い弧は正転、上の矢印は前方。F7で履帯を編集。" />
</definition>)TW"}};