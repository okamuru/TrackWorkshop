// Track Workshop geometry compiler. compileTrack is the native entry point.
// The SWML host supplies a verified mesh as data and a UTF-8 decoder.
// No code from the vehicle is executed. The Lua templates below are output text.
const twMountTemplate = new Uint8Array(mountMeshBuffer);

// Exact legacy XML pairs. Only the stock housing changes between each pair.
// Preserve every byte including whitespace for the workbench schema check.
const twHubUpgrades = [
  [
    [
      "<?xml version='1.0' encoding='utf-8'?>",
      '<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" ' +
        'value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" ' +
        'audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" ' +
        'mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" ' +
        'mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" ' +
        'block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0"' +
        ' constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" ' +
        'buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" ' +
        'force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" ' +
        'trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" ' +
        'light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" ' +
        'door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" ' +
        'logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" ' +
        'gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" ' +
        'mesh_2_name="stock_drive.mesh">',
      "  <sfx_datas>",
      '    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">',
      "      <sfx_layers>",
      '        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />',
      "      </sfx_layers>",
      "    </sfx_data>",
      "  </sfx_datas>",
      "  <surfaces>",
      '    <surface orientation="0" rotation="0" shape="3" trans_type="1">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="1" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="2" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="3" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="4" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="5" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </surfaces>",
      "  <buoyancy_surfaces>",
      '    <surface orientation="0" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="1" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="2" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="3" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="4" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="5" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </buoyancy_surfaces>",
      "  <logic_nodes>",
      '    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">',
      '      <position x="0" y="1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">',
      '      <position x="0" y="-1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">',
      '      <position x="0" y="0" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">',
      '      <position x="0" y="1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">',
      '      <position x="0" y="0" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">',
      '      <position x="0" y="-1" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" ' +
        'description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length;' +
        " 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression " +
        "wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 " +
        "reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction " +
        "impulse,21 torque API failures. Bool9 torque island allocated (not proof of external " +
        "engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 " +
        "COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 " +
        "longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), " +
        'bool 13 insufficient take-up.">',
      '      <position x="0" y="-1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">',
      '      <position x="0" y="0" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" ' +
        'description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on ' +
        'both sides. Zero returns to neutral.">',
      '      <position x="0" y="1" z="-1" />',
      "    </logic_node>",
      "  </logic_nodes>",
      "  <voxels>",
      '    <voxel flags="1" physics_shape="0">',
      "      <position />",
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="-1" />',
      "    </voxel>",
      "  </voxels>",
      '  <voxel_min x="0" y="-1" z="-1" />',
      '  <voxel_max x="0" y="1" z="1" />',
      '  <voxel_physics_min x="0" y="0" z="0" />',
      '  <voxel_physics_max x="0" y="0" z="0" />',
      '  <bb_physics_min x="0" y="0" z="0" />',
      '  <bb_physics_max x="0" y="0" z="0" />',
      '  <constraint_pos_parent x="0" y="0" z="0" />',
      '  <constraint_pos_child x="0" y="0" z="0" />',
      '  <tooltip_properties short_description="Custom track / 履帯設計" description="Pipe at axle (+X). Mirror along X. Option+click drive hub in Track Tuner, then confirm before spawning." />',
      "</definition>",
    ].join("\n"),
    [
      "<?xml version='1.0' encoding='utf-8'?>",
      '<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" ' +
        'value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" ' +
        'audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" ' +
        'mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" ' +
        'mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" ' +
        'block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0"' +
        ' constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" ' +
        'buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" ' +
        'force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" ' +
        'trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" ' +
        'light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" ' +
        'door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" ' +
        'logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" ' +
        'gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" ' +
        'mesh_2_name="stock_drive.mesh">',
      "  <sfx_datas>",
      '    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">',
      "      <sfx_layers>",
      '        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />',
      "      </sfx_layers>",
      "    </sfx_data>",
      "  </sfx_datas>",
      "  <surfaces>",
      '    <surface orientation="0" rotation="0" shape="3" trans_type="1">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </surfaces>",
      "  <buoyancy_surfaces>",
      '    <surface orientation="0" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="1" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="2" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="3" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="4" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="5" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </buoyancy_surfaces>",
      "  <logic_nodes>",
      '    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">',
      '      <position x="0" y="1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">',
      '      <position x="0" y="-1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">',
      '      <position x="0" y="0" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">',
      '      <position x="0" y="1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">',
      '      <position x="0" y="0" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">',
      '      <position x="0" y="-1" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" ' +
        'description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length;' +
        " 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression " +
        "wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 " +
        "reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction " +
        "impulse,21 torque API failures. Bool9 torque island allocated (not proof of external " +
        "engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 " +
        "COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 " +
        "longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), " +
        'bool 13 insufficient take-up.">',
      '      <position x="0" y="-1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">',
      '      <position x="0" y="0" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" ' +
        'description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on ' +
        'both sides. Zero returns to neutral.">',
      '      <position x="0" y="1" z="-1" />',
      "    </logic_node>",
      "  </logic_nodes>",
      "  <voxels>",
      '    <voxel flags="1" physics_shape="0">',
      "      <position />",
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="-1" />',
      "    </voxel>",
      "  </voxels>",
      '  <voxel_min x="0" y="-1" z="-1" />',
      '  <voxel_max x="0" y="1" z="1" />',
      '  <voxel_physics_min x="0" y="0" z="0" />',
      '  <voxel_physics_max x="0" y="0" z="0" />',
      '  <bb_physics_min x="0" y="0" z="0" />',
      '  <bb_physics_max x="0" y="0" z="0" />',
      '  <constraint_pos_parent x="0" y="0" z="0" />',
      '  <constraint_pos_child x="0" y="0" z="0" />',
      '  <tooltip_properties short_description="Custom track / 履帯設計" description="Pipe at axle (+X). Mirror along X. Option+click drive hub in Track Tuner, then confirm before spawning." />',
      "</definition>",
    ].join("\n"),
  ],
  [
    [
      "<?xml version='1.0' encoding='utf-8'?>",
      '<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" ' +
        'value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" ' +
        'audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" ' +
        'mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" ' +
        'mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" ' +
        'block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0"' +
        ' constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" ' +
        'buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" ' +
        'force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" ' +
        'trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" ' +
        'light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" ' +
        'door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" ' +
        'logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" ' +
        'gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" ' +
        'mesh_2_name="stock_drive.mesh">',
      "  <sfx_datas>",
      '    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">',
      "      <sfx_layers>",
      '        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />',
      "      </sfx_layers>",
      "    </sfx_data>",
      "  </sfx_datas>",
      "  <surfaces>",
      '    <surface orientation="0" rotation="0" shape="3" trans_type="1">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="1" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="2" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="3" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="4" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="5" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </surfaces>",
      "  <buoyancy_surfaces>",
      '    <surface orientation="0" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="1" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="2" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="3" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="4" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="5" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </buoyancy_surfaces>",
      "  <logic_nodes>",
      '    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">',
      '      <position x="0" y="1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">',
      '      <position x="0" y="-1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">',
      '      <position x="0" y="0" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">',
      '      <position x="0" y="1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">',
      '      <position x="0" y="0" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">',
      '      <position x="0" y="-1" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" ' +
        'description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length;' +
        " 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression " +
        "wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 " +
        "reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction " +
        "impulse,21 torque API failures. Bool9 torque island allocated (not proof of external " +
        "engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 " +
        "COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 " +
        "longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), " +
        'bool 13 insufficient take-up.">',
      '      <position x="0" y="-1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">',
      '      <position x="0" y="0" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" ' +
        'description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on ' +
        'both sides. Zero returns to neutral.">',
      '      <position x="0" y="1" z="-1" />',
      "    </logic_node>",
      "  </logic_nodes>",
      "  <voxels>",
      '    <voxel flags="1" physics_shape="0">',
      "      <position />",
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="-1" />',
      "    </voxel>",
      "  </voxels>",
      '  <voxel_min x="0" y="-1" z="-1" />',
      '  <voxel_max x="0" y="1" z="1" />',
      '  <voxel_physics_min x="0" y="0" z="0" />',
      '  <voxel_physics_max x="0" y="0" z="0" />',
      '  <bb_physics_min x="0" y="0" z="0" />',
      '  <bb_physics_max x="0" y="0" z="0" />',
      '  <constraint_pos_parent x="0" y="0" z="0" />',
      '  <constraint_pos_child x="0" y="0" z="0" />',
      '  <tooltip_properties short_description="Custom track / 履帯設計" description="Blue arc: forward rotation. Top arrow: front (+Z). Pipe: +X. Mirror across X. Press F7 to edit. / 青い弧は正転、上の矢印は前方。F7で履帯を編集。" />',
      "</definition>",
    ].join("\n"),
    [
      "<?xml version='1.0' encoding='utf-8'?>",
      '<definition name="Track Workshop - Drive Hub" category="1" type="66" mass="30" ' +
        'value="300" flags="8192" tags="track,drive,sprocket,hub,suspension,履帯,駆動輪" ' +
        'audio_filename_start="" audio_filename_loop="" audio_filename_end="" audio_gain="1" ' +
        'mesh_data_name="track_frame.mesh" mesh_0_name="stock_roller.mesh" ' +
        'mesh_1_name="stock_link.mesh" mesh_editor_only_name="editor_preview.mesh" ' +
        'block_type="0" child_name="" extender_name="" constraint_type="0" constraint_axis="0"' +
        ' constraint_range_of_motion="0" max_motor_force="0" seat_type="0" buoy_radius="1" ' +
        'buoy_factor="1" buoy_force="100" force_emitter_max_force="1000" ' +
        'force_emitter_max_vector="0" engine_max_force="1000" trans_conn_type="0" ' +
        'trans_type="0" wheel_radius="0" button_type="0" light_intensity="0" light_range="0" ' +
        'light_ies_map="" light_fov="0" light_type="0" door_lower_limit="0" ' +
        'door_upper_limit="0" dynamic_min_rotation="0" dynamic_max_rotation="0" ' +
        'logic_gate_type="0" indicator_type="0" connector_type="0" magnet_force="0" ' +
        'gyro_type="0" rudder_surface_area="0" lua_filename="track.lua" ' +
        'mesh_2_name="stock_drive.mesh">',
      "  <sfx_datas>",
      '    <sfx_data sfx_name="codex_track_loop_v11" sfx_range_inner="2" sfx_range_outer="60" sfx_priority="2" sfx_is_underwater_affected="true">',
      "      <sfx_layers>",
      '        <sfx_layer sfx_filename_start="track_rattle.ogg" sfx_filename_loop="" sfx_filename_end="" sfx_gain="1" sfx_volume_fade_speed="0.1" sfx_pitch_fade_speed="0.1" />',
      "      </sfx_layers>",
      "    </sfx_data>",
      "  </sfx_datas>",
      "  <surfaces>",
      '    <surface orientation="0" rotation="0" shape="3" trans_type="1">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </surfaces>",
      "  <buoyancy_surfaces>",
      '    <surface orientation="0" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="1" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="2" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="3" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="4" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      '    <surface orientation="5" rotation="0" shape="1" trans_type="0">',
      '      <position x="0" y="0" z="0" />',
      "    </surface>",
      "  </buoyancy_surfaces>",
      "  <logic_nodes>",
      '    <logic_node orientation="0" label="Variable Brake" mode="1" type="1" description="0 releases the brake. 1 locks the track. Brake ON overrides this input.">',
      '      <position x="0" y="1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Supported Mass" mode="1" type="1" description="Per side in kg. Zero uses the value in Track Tuner.">',
      '      <position x="0" y="-1" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Brake" mode="1" type="0" description="Lock track and apply friction-limited braking; also loads connected power shaft.">',
      '      <position x="0" y="0" z="1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Disable Physics" mode="1" type="0" description="Read real ground and animate but apply no forces.">',
      '      <position x="0" y="1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Speed" mode="0" type="1" description="Local +Z body speed.">',
      '      <position x="0" y="0" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Ground Contact" mode="0" type="0" description="Any roller within suspension travel.">',
      '      <position x="0" y="-1" z="-1" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Diagnostics" mode="0" type="5" ' +
        'description="Numbers 1-3 compression wheels1-3; 4-6 ray distance wheels1-3; 7 length;' +
        " 8 links; 9 speed; 10 render failures; 11 impulse failures; 12-14 compression " +
        "wheels4-6; 15-17 distance wheels4-6. Bools1-3 contact wheels1-3,4 physics,5 " +
        "reserved,6-8 contact wheels4-6. Numbers18 shaft RPS,19 belt m/s,20 traction " +
        "impulse,21 torque API failures. Bool9 torque island allocated (not proof of external " +
        "engine connection). Numbers22 effective supported mass,23 commanded support N,24-26 " +
        "COM offsets XYZ. Bool10 nonzero offset configured. Numbers27 lateral slip,28 " +
        "longitudinal slip m/s,29 saturated contact count. Number 32 tension estimate (N), " +
        'bool 13 insufficient take-up.">',
      '      <position x="0" y="-1" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Drive Axle Power" mode="1" type="2" description="Power pipe on axle, local +X face. Mirror X for opposite side.">',
      '      <position x="0" y="0" z="0" />',
      "    </logic_node>",
      '    <logic_node orientation="0" label="Suspension Control" mode="1" type="5" ' +
        'description="Numbers in metres: 1 lift, 2 front up (+Z), 3 right up. Same signal on ' +
        'both sides. Zero returns to neutral.">',
      '      <position x="0" y="1" z="-1" />',
      "    </logic_node>",
      "  </logic_nodes>",
      "  <voxels>",
      '    <voxel flags="1" physics_shape="0">',
      "      <position />",
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="0" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="-1" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="-1" z="0" />',
      "    </voxel>",
      '    <voxel flags="2">',
      '      <position x="0" y="1" z="-1" />',
      "    </voxel>",
      "  </voxels>",
      '  <voxel_min x="0" y="-1" z="-1" />',
      '  <voxel_max x="0" y="1" z="1" />',
      '  <voxel_physics_min x="0" y="0" z="0" />',
      '  <voxel_physics_max x="0" y="0" z="0" />',
      '  <bb_physics_min x="0" y="0" z="0" />',
      '  <bb_physics_max x="0" y="0" z="0" />',
      '  <constraint_pos_parent x="0" y="0" z="0" />',
      '  <constraint_pos_child x="0" y="0" z="0" />',
      '  <tooltip_properties short_description="Custom track / 履帯設計" description="Blue arc: forward rotation. Top arrow: front (+Z). Pipe: +X. Mirror across X. Press F7 to edit. / 青い弧は正転、上の矢印は前方。F7で履帯を編集。" />',
      "</definition>",
    ].join("\n"),
  ],
];

// Lua route and suspension templates for the game component.
const routeRuntime = [
  "-- Optional per-unit route. Generated constants refer to the ordered wheel table.",
  "local twFixed,twRoad,twLast,twDepth,twBase,twFilter={},{},{},0,0,0",
  "local twDirs={}",
  "local twCount,twError=0,0",
  "for j=0,95 do",
  " local a=j*PI/48",
  " twDirs[j+1]={math.cos(a),math.sin(a)}",
  "end",
  "-- In the Z/Y plane choose a fixed pivot whose tangent at design height",
  "-- has the configured compression slope. Reserve travel on each side of it.",
  "local twPairs={}",
  "local function twLinkage()",
  " twPairs={}",
  " local pending",
  " for _,i in ipairs(twRoad)do",
  "  local w,a=wheels[i],twAxes[i]",
  "  a.pair=nil",
  "  local c=1/math.sqrt(1+a.slope*a.slope)",
  "  a.radius=math.max(twArm,(w.rest-w.min+twReach+.001)/(1-math.abs(c*a.slope)))",
  "  a.pz=a.z-twDir*a.radius*c",
  "  a.py=a.y+twDir*a.radius*c*a.slope",
  "  if twMode==2 then",
  "   if pending and twAxes[pending].group==a.group and a.z-twAxes[pending].z>.001 then",
  "    local b=twAxes[pending]",
  "    local dz,dy=a.z-b.z,a.y-b.y",
  "    local pair={pending,i,z=(a.z+b.z)*.5,len=math.sqrt(dz*dz+dy*dy),angle=math.atan(dy,dz),",
  "                mount=(a.y+b.y)*.5+twArm*.65}",
  "    twPairs[#twPairs+1]=pair",
  "    b.pair=pair;a.pair=pair;pending=nil",
  "   else pending=i end",
  "  end",
  " end",
  "end",
  "local function twKinematics(points,comp,contact)",
  " for _,i in ipairs(twRoad)do",
  "  local w,a=wheels[i],twAxes[i]",
  "  if not a.pair then",
  "   if twMode==1 then",
  "    local dy=w.y-a.py",
  "    w.z=a.pz+twDir*math.sqrt(math.max(0,a.radius*a.radius-dy*dy))",
  "   else w.z=a.z+(w.y-a.y)*a.slope end",
  "  end",
  " end",
  " if #twPairs==0 then return end",
  " local patches={}",
  " for _,p in ipairs(points)do patches[p.id]=p end",
  " for _,pair in ipairs(twPairs)do",
  "  local i,j=pair[1],pair[2]",
  "  local u,v=wheels[i],wheels[j]",
  "  -- Bound rocking by angular stops, never displace a contact into the ground.",
  "  local tilt=math.asin(clamp((v.y-u.y)/pair.len,-1,1))",
  "  tilt=clamp(tilt,math.max(-PI*.5,pair.angle-twMax),math.min(PI*.5,pair.angle+twMax))",
  "  local dy,dz=pair.len*math.sin(tilt),pair.len*math.cos(tilt)",
  "  local leftY,rightY=u.y,v.y",
  "  local base=math.max(leftY,rightY-dy)",
  "  u.y=base;v.y=base+dy",
  "  u.z=pair.z-dz*.5;v.z=pair.z+dz*.5",
  "  pair.tilt=tilt-pair.angle",
  "  local p,q=patches[i],patches[j]",
  "  -- When the rocker reaches its stop, only the supported side may",
  "  -- transmit force. Preserve total support and remove the lifted patch.",
  "  if u.y>leftY+.00001 then contact[i]=false end",
  "  if v.y>rightY+.00001 then contact[j]=false end",
  "  if p and q then",
  "   local force=p.fn+q.fn",
  "   local share=not contact[i] and 0 or not contact[j] and 1 or .5",
  "   p.fn=force*share;q.fn=force-p.fn",
  "   p.fy=p.fn*p.ny;q.fy=q.fn*q.ny",
  "  end",
  "  comp[i]=u.y-u.baseY;comp[j]=v.y-v.baseY",
  " end",
  " for k=#points,1,-1 do",
  "  local i=points[k].id",
  "  if twAxes[i].pair and not contact[i] then table.remove(points,k) end",
  " end",
  "end",
  "-- All arm pieces share the roller mesh. Counter its baked basis locally.",
  "local function drawArm(m)",
  " local radial,width=twRadial or 1,twWidth or 1",
  " m[1]=m[1]/radial;m[3]=m[3]/radial",
  " m[5]=m[5]/width;m[6]=m[6]/width;m[7]=m[7]/width",
  " m[10]=m[10]/radial;m[11]=m[11]/radial",
  " if component.renderMesh0(m)==false then renderFailures=renderFailures+1 end",
  "end",
  "local function twArms()",
  " local function bar(z,y,z2,y2,thickness)",
  "  local dz,dy=z2-z,y2-y",
  "  local length=math.sqrt(dz*dz+dy*dy)",
  "  if length<.0001 then return end",
  "  -- Align the roller axle (local Y) with the arm. Keep X/Z circular.",
  "  -- Offset the midpoint by the stock mesh's axial centre, as in armFrames.",
  "  local radial=thickness/.65",
  "  local scale,center=radial/length,.5+.000355/.19",
  "  local m=matrixBasis(radial,0,0, 0,dy/.19,dz/.19, 0,-dz*scale,dy*scale,",
  "                      twLane,y+dy*center,z+dz*center)",
  "  drawArm(m)",
  " end",
  " for _,i in ipairs(twRoad)do",
  "  local a,w=twAxes[i],wheels[i]",
  "  -- Bridge the gap to the inner face, including staggered and narrow discs.",
  "  local disc=a.parts[a.wheelCount]",
  "  local x=disc[1];local length=math.abs(twLane-x)",
  "  if length>.001 then",
  "   local pin=matrixBasis(0,0,.15,(length+.024)/.19,0,0,0,.15,0,(x+twLane)*.5,w.y,w.z)",
  "   drawArm(pin)",
  "  end",
  "  if not a.pair then",
  "   if twMode==1 then bar(a.pz,a.py,w.z,w.y,.086)",
  "   else bar(a.z-twArm*twDir*.8,a.y+twArm*.6,w.z,w.y,.086) end",
  "  elseif a.pair[1]==i then",
  "   local pair=a.pair",
  "   local v=wheels[pair[2]]",
  "   local cy=(w.y+v.y)*.5",
  "   -- Keep the rocker rigid, including the first frame before a contact tick.",
  "   local dy=clamp((v.y-w.y)/pair.len,-1,1)",
  "   local dz=math.sqrt(math.max(0,1-dy*dy))",
  "   local along=pair.len/.19",
  "   local offset=along*.000355",
  "   local r=.11/.65",
  "   local rocker=matrixBasis(r,0,0, 0,dy*along,dz*along, 0,-dz*r,dy*r,",
  "                            twLane,cy+dy*offset,pair.z+dz*offset)",
  "   drawArm(rocker)",
  "   -- Always draw the post on the same local axis and in the same slot.",
  "   -- At full compression let it slide through its upper mount. Keep the",
  "   -- lower end at the rocker and a short stub inside the pivot radius.",
  "   local height=math.max(.04,pair.mount-cy)",
  "   local s=.095/.65",
  "   local post=matrixBasis(s,0,0, 0,-height/.19,0, 0,0,-s,",
  "                          twLane,cy+height*(.5-.000355/.19),pair.z)",
  "   drawArm(post)",
  "  end",
  " end",
  "end",
  "",
  "local twRebuild,twTension,twShift=nil,0,0",
  "local function twReset()",
  " twLast={};twDepth=twSlack;twBase=0;twFilter=twSlack;twCount=0;twError=0",
  " twFixed={};twRoad={};twShift=0;twTension=0",
  " for i,w in ipairs(wheels) do",
  "  local axis=twAxes[i]",
  "  axis.turn=1",
  "  if axis.kind==0 then twRoad[#twRoad+1]=i elseif axis.kind==1 then twFixed[#twFixed+1]=i end",
  "  if not axis.z then axis.z=w.z;axis.y=axis.design;axis.drop=axis.design-w.baseY end",
  "  w.z=axis.z-axis.drop*axis.slope",
  "  w.y=w.baseY;w.r=axis.r;w.contact=w.r+.015+twExtra",
  " end",
  " twLinkage()",
  " if twHold then",
  "  -- Measure on the design line, before unloading the suspension for spawning.",
  "  for _,i in ipairs(twRoad)do local w=wheels[i];w.z=twAxes[i].z;w.y=twAxes[i].y end",
  "  terrainGuides={}",
  "  twRebuild()",
  "  for _,i in ipairs(twRoad)do wheels[i].y=wheels[i].baseY end",
  "  twLast={}",
  " end",
  " twKinematics({},{},{})",
  " for j,i in ipairs(twOrder)do twAxes[i].turn=twTurns[j] end",
  "end",
  "-- Couple the spring forces only between loaded contacts in a group.",
  "-- Preserve their total normal force; never create support in the air.",
  "local function twBalance(points)",
  " if twMode==2 then return end",
  " local groups={}",
  " for _,p in ipairs(points) do",
  "  local id=twAxes[p.id].group",
  "  if id>0 then",
  "   local g=groups[id] or {0,0}",
  "   g[1]=g[1]+p.fn;g[2]=g[2]+1;groups[id]=g",
  "  end",
  " end",
  " for _,p in ipairs(points) do",
  "  local g=groups[twAxes[p.id].group]",
  "  if g then p.fn=g[1]/g[2];p.fy=p.fn*p.ny end",
  " end",
  "end",
  "-- Reuse high-water buffers for support samples and path segments.",
  "-- Only the fitted route is published to sample(); trial positions are private.",
  "local twPts,twSegments,twUpper,twNormals={},{},{},{}",
  "local twN,twS,twU=0,0,0",
  "local function add(z,y)",
  " twN=twN+1",
  " local p=twPts[twN]",
  " if not p then p={};twPts[twN]=p end",
  " p.z=z;p.y=y",
  "end",
  "local function segment(z,y,u,v)",
  " local dz,dy=u-z,v-y;local len=math.sqrt(dz*dz+dy*dy)",
  " if len<1e-8 then return end",
  " twS=twS+1",
  " local p=twSegments[twS]",
  " if not p then p={};twSegments[twS]=p end",
  " p.z=z;p.y=y;p.dz=dz;p.dy=dy;p.len=len",
  " total=total+len",
  "end",
  "local twNearby={}",
  "-- A hanging span has constant curvature between supports. Subtract the",
  "-- free parabola, then take the least concave majorant of the rim heights.",
  "-- Its straight sections become tangent free spans after adding sag back.",
  "-- The same result is used to measure length and to draw the final links.",
  "local twKnots,twRise={},{}",
  "local function twFit(r,h)",
  " if h<=r.clear then",
  "  twKnots[1]=0;twKnots[2]=r.count;twRise[1]=0;twRise[2]=0",
  "  return 2",
  " end",
  " local n=r.count",
  " local top=1;twKnots[1]=0;twRise[1]=0",
  " for k=1,r.nfloor+1 do",
  "  local j=k<=r.nfloor and r.floors[k] or n",
  "  local q=r[j]",
  "  local lift=j==n and 0 or q[3]-q[1]+h*q[2]",
  "  if j==n or lift>0 then",
  "   while top>=2 do",
  "    local d=twKnots[top]",
  "    if (twRise[top]-twRise[top-1])*(j-d)>(lift-twRise[top])*(d-twKnots[top-1]) then break end",
  "    top=top-1",
  "   end",
  "   top=top+1;twKnots[top]=j;twRise[top]=lift",
  "  end",
  " end",
  " return top",
  "end",
  "-- The finite differences of a parabola form an arithmetic progression.",
  "-- Trial lengths need only the slope at each knot and one increment per step.",
  "local function twSlackLength(depth,apply)",
  " local delta=0",
  " local min,sqrt=math.min,math.sqrt",
  " for i=1,twU do",
  "  local r=twUpper[i]",
  "  local y=r.y;local h=min(depth*r.factor,r.limit);local dz2=r.dz*r.dz",
  "  local top=twFit(r,h)",
  "  local step=4*h/(r.count*r.count)",
  "  local start=delta-r.length;delta=start",
  "  for k=2,top do",
  "   local l,u=twKnots[k-1],twKnots[k]",
  "   local dy=r.dy+step*(2*l+1-r.count)+(twRise[k]-twRise[k-1])/(u-l)",
  "   if apply then",
  "    for j=l+1,u do",
  "     local p=twSegments[r.first+j-1]",
  "     local len=sqrt(dz2+dy*dy)",
  "     p.y=y;p.dy=dy;p.len=len",
  "     delta=delta+len;y=y+dy;dy=dy+step*2",
  "    end",
  "   else",
  "    for j=l+1,u do delta=delta+sqrt(dz2+dy*dy);dy=dy+step*2 end",
  "   end",
  "  end",
  "  if apply then r.length=delta-start end",
  " end",
  " return total+delta",
  "end",
  "local function twBuildPath()",
  " twN=0;twS=0;twU=0;total=0",
  " if #twOrder>1 then",
  "  local normals=twNormals;local n=#twOrder",
  "  for j,i in ipairs(twOrder)do",
  "   local a,b=wheels[i],wheels[twOrder[j%n+1]]",
  "   local dz,dy=b.z-a.z,b.y-a.y",
  "   local d=math.sqrt(dz*dz+dy*dy)",
  "   local dr=a.r*twTurns[j]-b.r*twTurns[j%n+1]",
  "   if d<=math.abs(dr)+1e-7 then normals=nil;break end",
  "   normals[j]=math.atan(dy,dz)-math.acos(clamp(dr/d,-1,1))",
  "  end",
  "  if normals then",
  "   for j,i in ipairs(twOrder)do",
  "    local w=wheels[i];local a=normals[(j-2)%n+1];local span=(normals[j]-a)%(2*PI)",
  "    if twTurns[j]<0 then a=a+PI end",
  "    if n>2 and span>PI+1e-7 then span=span-2*PI end",
  "    local steps=math.max(1,math.ceil(math.abs(span)*16))",
  "    for k=0,steps do",
  "     local t=a+span*k/steps",
  "     add(w.z+w.r*math.cos(t),w.y+w.r*math.sin(t))",
  "    end",
  "   end",
  "  end",
  " end",
  " if twN==0 then",
  "  -- Fixed-wheel support values survive suspension movement. Only the",
  "  -- idler and sprung wheels need to compete with them on later ticks.",
  "  local idler=wheels[twId]",
  "  for i=1,96 do",
  "   local dir=twDirs[i]",
  "   local dz,dy=dir[1],dir[2]",
  "   if not dir.fixed then",
  "    local best=-math.huge",
  "    for k=1,#wheels do",
  "     if k~=twId and twAxes[k].kind~=0 then",
  "      local w=wheels[k];local d=w.z*dz+w.y*dy+w.r",
  "      if d>best then best=d;dir.fixed=k end",
  "     end",
  "    end",
  "    dir.score=best",
  "   end",
  "   local score,owner=dir.score,dir.fixed",
  "   for k=1,#twRoad do",
  "    local j=twRoad[k];local w=wheels[j]",
  "    local d=w.z*dz+w.y*dy+w.r",
  "    if d>score or d==score and j<owner then score=d;owner=j end",
  "   end",
  "   local d=idler.z*dz+idler.y*dy+idler.r",
  "   local winner=(d>score or d==score and twId<owner) and twId or owner",
  "   local w=wheels[winner]",
  "   add(w.z+w.r*dz,w.y+w.r*dy)",
  "   dir.owner=winner;dir.margin=d-score",
  "  end",
  " end",
  " -- Define sag over the whole upper run. Splitting a span at a rising",
  " -- wheel must not assign the full sag to both of the shorter spans.",
  " local left,right=math.huge,-math.huge",
  " for i=1,#wheels do",
  "  local z=wheels[i].z",
  "  if z<left then left=z end",
  "  if z>right then right=z end",
  " end",
  " local width=math.max(.04,right-left)",
  " local solve=twHold and twBase>0",
  " local abs,sqrt,max,min=math.abs,math.sqrt,math.max,math.min",
  " for i=1,twN do",
  "  local a,b=twPts[i],twPts[i%twN+1];local span=a.z-b.z",
  "  a.first=twS+1",
  "  local upper=span>.04 and (twDepth>0 or twHold)",
  "  local bottom=span<-.06 and #twRoad>1 and #twOrder==0",
  "  if upper or bottom then",
  "   local steps=math.min(160,math.ceil(math.abs(span)/.05))",
  "   local z0,y0=a.z,a.y",
  "   local nearby=0",
  "   local lo,hi=min(a.z,b.z),max(a.z,b.z)",
  "   for k=1,#wheels do",
  "    local w=wheels[k]",
  "    if w.z+w.r>lo and w.z-w.r<hi then",
  "     nearby=nearby+1;twNearby[nearby]=w",
  "    end",
  "   end",
  "   local road=1",
  "   local curve",
  "   if upper then",
  "    twU=twU+1;curve=twUpper[twU]",
  "    if not curve then curve={floors={}};twUpper[twU]=curve end",
  "    curve.first=twS+1;curve.count=steps;curve.y=a.y",
  "    curve.dz=-span/steps;curve.dy=(b.y-a.y)/steps;curve.limit=span*.25;curve.at=total",
  "    curve.factor=math.min(1,span/width)^2;curve.nfloor=0;curve.clear=math.huge",
  "   end",
  "   for j=1,steps do",
  "    local t=j/steps;local z,y=a.z-span*t,a.y+(b.y-a.y)*t",
  "    if j<steps then",
  "     if upper then",
  "      y=-math.huge",
  "     else",
  "      for k=road,#twRoad-1 do",
  "       local wi=twRoad[k];local l,r=wheels[wi],wheels[twRoad[k+1]]",
  "       if z>=l.z and z<=r.z and r.z-l.z>1e-6 then",
  "        road=k;local u=(z-l.z)/(r.z-l.z);local g=terrainGuides[wi]",
  "        local v=l.y-l.r+(r.y-r.r-l.y+l.r)*u*u*(3-2*u)",
  "        if g and twRoad[k+1]==wi+1 then",
  "         local h=math.min(3,math.floor(u*4))",
  "         if g[h+1] and g[h+2] then v=math.max(v,g[h+1]+(g[h+2]-g[h+1])*(4*u-h)) end",
  "        end",
  "        y=math.max(y,v);break",
  "       end",
  "      end",
  "     end",
  "     for wi=1,nearby do",
  "      local w=twNearby[wi]",
  "      local x=z-w.z",
  "      if abs(x)<w.r then",
  "       local arc=sqrt(max(0,w.r*w.r-x*x))",
  "       if upper and w.y<=a.y+(b.y-a.y)*t then y=math.max(y,w.y+arc)",
  "       elseif bottom then y=math.min(y,w.y-arc)end",
  "      end",
  "     end",
  "    end",
  "    if curve then",
  "     local flat=a.y+(b.y-a.y)*t",
  "     local q=curve[j]",
  "     if not q then q={};curve[j]=q end",
  "     q[1]=flat;q[2]=4*t*(1-t);q[3]=y",
  "     if j<steps and y>flat-curve.limit*q[2] then",
  "      curve.nfloor=curve.nfloor+1;curve.floors[curve.nfloor]=j",
  "      curve.clear=min(curve.clear,(flat-y)/q[2])",
  "     end",
  "     y=max(y,flat)",
  "    end",
  "    segment(z0,y0,z,y);z0=z;y0=y",
  "   end",
  "   if curve then curve.length=total-curve.at end",
  "  else segment(a.z,a.y,b.z,b.y)end",
  "  a.last=twS",
  " end",
  " -- The design length and non-locked rendering must use the same fit.",
  " if not solve and twDepth>0 then total=twSlackLength(twDepth,true)",
  " elseif twHold then",
  "  -- The straight line between sampled support points can cross a third",
  "  -- wheel. Use the same tangent fit at zero sag as the length baseline.",
  "  for i=1,twU do",
  "   if twUpper[i].clear<0 then total=twSlackLength(0,true);break end",
  "  end",
  " end",
  "end",
  "",
  "-- Two straight tangent spans change length when an end idler moves.",
  "-- Keep the rest of the path and translate its end arc in place. If an",
  "-- owner changes or the terrain crosses either span, use full geometry.",
  "local function twSlide(sign,limit)",
  " if #twOrder~=0 or twN~=96 then return false end",
  " local idler=wheels[twId]",
  " local first,last,travel=nil,nil,limit",
  " for i=1,96 do",
  "  local d=twDirs[i]",
  "  local speed=sign*d[1]",
  "  if d.margin==0 and speed~=0 then return false end",
  "  if d.margin*speed<0 then travel=math.min(travel,-d.margin/speed) end",
  "  if d.owner~=twDirs[i%96+1].owner and (d.owner==twId or twDirs[i%96+1].owner==twId) then",
  "   if last then return false end",
  "   if first then last=i else first=i end",
  "  end",
  " end",
  " if not last or travel<1e-6 then return false end",
  " local function span(i)",
  "  local a,b=twPts[i],twPts[i%96+1]",
  "  local dz,dy=b.z-a.z,b.y-a.y",
  "  local s=(twDirs[i].owner==twId and -1 or 1)*sign",
  "  if dz*s>=0 or math.abs(dz)<=travel then return end",
  "  if dz>0 and #twRoad>1 then",
  "   for k=1,#twRoad-1 do",
  "    local l,r=wheels[twRoad[k]],wheels[twRoad[k+1]]",
  "    if l.z<b.z and r.z>a.z and r.z>l.z then return end",
  "   end",
  "  end",
  "  local actual=0",
  "  for j=a.first,a.last do actual=actual+twSegments[j].len end",
  "  local len=math.sqrt(dz*dz+dy*dy)",
  "  if math.abs(actual-len)>.00005 then return end",
  "  return dz,dy,s,len",
  " end",
  " local x,y,s,l=span(first)",
  " if not x then return false end",
  " local u,v,t,m=span(last)",
  " if not u then return false end",
  " local target=total-twBase",
  " local gain=-(x*s/l+u*t/m)",
  " if gain<.05 then return false end",
  " local shift=math.min(limit,target/gain)",
  " for j=1,3 do",
  "  local a,b=x+s*shift,u+t*shift",
  "  local err=target+math.sqrt(a*a+y*y)+math.sqrt(b*b+v*v)-l-m",
  "  if math.abs(err)<.00001 or shift==limit then break end",
  "  shift=math.min(limit,shift+err/gain)",
  " end",
  " if shift>travel or shift<=0 then return false end",
  " if math.sqrt((x+s*shift)^2+y*y)+math.sqrt((u+t*shift)^2+v*v)-l-m+target<-.0001 then return false end",
  " local function clear(i,dx,dy)",
  "  local a=twPts[i];local z=a.z+(twDirs[i].owner==twId and sign*shift or 0)",
  "  local d=dx*dx+dy*dy",
  "  for _,w in ipairs(wheels)do",
  "   local wz=w.z+(w==idler and sign*shift or 0)",
  "   local f=clamp(((wz-z)*dx+(w.y-a.y)*dy)/d,0,1)",
  "   local q,r=z+f*dx-wz,a.y+f*dy-w.y",
  "   -- A chord of the 96-sample envelope is inside its analytical",
  "   -- circle by at most the angular sampling tolerance.",
  "   if q*q+r*r<(w.r*.99785)^2 then return false end",
  "  end",
  "  return true",
  " end",
  " if not clear(first,x+s*shift,y) or not clear(last,u+t*shift,v) then return false end",
  " idler.z=idler.z+sign*shift",
  " twShift=shift",
  " for i=1,96 do",
  "  local a=twPts[i]",
  "  if i==first or i==last then",
  "   local b=twPts[i%96+1]",
  "   local z=a.z+(twDirs[i].owner==twId and sign*shift or 0)",
  "   local dz=b.z+(twDirs[i%96+1].owner==twId and sign*shift or 0)-z",
  "   local n=a.last-a.first+1",
  "   local dy=(b.y-a.y)/n",
  "   dz=dz/n",
  "   local len=math.sqrt(dz*dz+dy*dy)",
  "   for j=a.first,a.last do",
  "    local p=twSegments[j]",
  "    total=total+len-p.len",
  "    p.z=z+(j-a.first)*dz;p.y=a.y+(j-a.first)*dy",
  "    p.dz=dz;p.dy=dy;p.len=len",
  "   end",
  "  elseif twDirs[i].owner==twId then",
  "   for j=a.first,a.last do local p=twSegments[j];p.z=p.z+sign*shift end",
  "  end",
  " end",
  " twError=total-twBase",
  " twTension=twRate*shift*shift/math.max(1e-9,target-twError)",
  " return true",
  "end",
  "",
  "local function twPublish()",
  " if twHold and twBase>0 then",
  "  if twError<-.0001 and twU>0 then",
  "   -- For a shallow parabolic return, extra length is approximately",
  "   -- proportional to depth squared. Bracket it for clipped/sloping runs.",
  "   local lo,hi=0,0",
  "   for i=1,twU do",
  "    local r=twUpper[i];hi=math.max(hi,r.limit/r.factor)",
  "   end",
  "   local h=math.min(hi,twDepth>0 and twDepth or .1)",
  "   for j=1,19 do",
  "    local extra=twSlackLength(h,false)-total",
  "    local e=extra+twError",
  "    if math.abs(e)<.0001 or h==hi and e<0 then break end",
  "    if e<0 then lo=h else hi=h end",
  "    local nextH=j<5 and extra>1e-10 and h*math.sqrt(-twError/extra) or 0",
  "    h=nextH>lo and nextH<hi and nextH or (lo+hi)*.5",
  "   end",
  "   twDepth=h;total=twSlackLength(h,true)",
  "  else twDepth=0 end",
  "  twLast.depth=twDepth;twError=total-twBase",
  " end",
  " COUNT=math.max(1,math.floor(total/PITCH+.5))",
  " if twHold then",
  "  if twCount==0 then twCount=COUNT end",
  "  COUNT=twCount",
  " end",
  " local scale=COUNT/math.max(total,1e-9)",
  " local start=0",
  " for j=1,twS do",
  "  local p=twSegments[j]",
  "  p.start=start*scale;p.units=p.len*scale;start=start+p.len",
  "  path[j]=p",
  " end",
  " for j=#path,twS+1,-1 do path[j]=nil end",
  " if twBase==0 then twBase=total end",
  "end",
  "-- Solve the idler travel against the remaining length error. Translation",
  "-- is in the belt plane along the approach to the opposite end of the row.",
  "twRebuild=function()",
  " local same=twLast.depth==twDepth",
  " local tol=twHold and .00025 or 0",
  " if #twOrder==0 and twLast.guides~=terrainGuides then",
  "  for i=1,N-1 do",
  "   local a,b=twLast.guides and twLast.guides[i],terrainGuides[i]",
  "   if not a or not b then same=false;break end",
  "   -- End samples follow the wheels. Compare interior terrain probes",
  "   -- against the last *published* geometry, not just the previous tick.",
  "   for j=1,5 do",
  "    if a[j]~=b[j] and (not a[j] or not b[j] or math.abs(a[j]-b[j])>tol) then same=false;break end",
  "   end",
  "  end",
  " end",
  " for _,i in ipairs(twRoad) do",
  "  if not twLast[i] or math.abs(twLast[i]-wheels[i].y)>tol or math.abs(twLast[-i]-wheels[i].z)>tol then same=false;break end",
  " end",
  " if same then return end",
  " for _,i in ipairs(twRoad)do twLast[i]=wheels[i].y;twLast[-i]=wheels[i].z end",
  " twLast.depth=twDepth;twLast.guides=terrainGuides",
  " if not twHold or twBase==0 then twBuildPath();twPublish();return end",
  " local w,a=wheels[twId],twAxes[twId]",
  " local inward=0",
  " for _,i in ipairs(twRoad)do inward=inward+twAxes[i].z-a.z end",
  " if math.abs(inward)<1e-6 then",
  "  for _,v in ipairs(wheels)do if v.mesh==2 then inward=v.z-a.z end end",
  " end",
  " local sign=inward<0 and -1 or 1",
  " local limit=twStroke",
  " -- Do not pull the main idler through a nearby wheel.",
  " for _,v in ipairs(wheels)do",
  "  if v~=w then",
  "   local dz=(v.z-a.z)*sign",
  "   local d=(w.r+v.r+.005)^2-(v.y-w.y)^2",
  "   if dz>0 and d>0 then limit=math.min(limit,math.max(0,dz-math.sqrt(d))) end",
  "  end",
  " end",
  " local function at(x)",
  "  w.z=a.z+sign*x;twShift=x;twBuildPath();twError=total-twBase",
  " end",
  " at(0);twTension=0",
  " if twError<=.0005 or limit<=0 or twSlide(sign,limit) then twPublish();return end",
  " local initial=twError",
  " local function slope()return (initial-twError)/twShift end",
  " -- Start from the last measured leverage on difficult geometries.",
  " at(math.min(limit,initial/(twLast.gain or 2)))",
  " for k=1,3 do",
  "  if math.abs(twError)<.0005 or (twShift>=limit and twError>0) or twError<0 then break end",
  "  local gain=slope()",
  "  if gain<=.02 then break end",
  "  at(math.min(limit,twShift+twError/gain))",
  " end",
  " if twError>=initial or slope()<=.02 then at(0);twPublish();return end",
  " -- dL/dx converts idler spring force to longitudinal belt tension.",
  " twLast.gain=clamp(slope(),1,2)",
  " twTension=twRate*twShift/math.max(.02,slope())",
  " twPublish()",
  "end",
  "local function twUpdate(dt)",
  " if twHold then return end",
  " local slack=twSlack",
  " -- A short run frees some belt length. Shaft speed pulls slack out.",
  " local freed=math.max(-.35,math.min(.35,(twBase-total)*.45))",
  " local aim=math.min(.6,math.max(0,slack+twMotion*(freed-math.abs(rotorRPS)*slack/60)))",
  " twFilter=twFilter+(aim-twFilter)*math.min(1,dt*8)",
  " twDepth=twMotion>0 and math.floor(twFilter*1000+.5)/1000 or slack",
  "end",
  "local function twDraw()",
  " for i,w in ipairs(wheels)do",
  "  local angle=(w.mesh==2 and spin or -phase*PITCH/(R*(w.r/.325)))*(twAxes[i].turn or 1)",
  "  local c0,s0=math.cos(angle),math.sin(angle)",
  "  for j,d in ipairs(twAxes[i].parts)do",
  "   local scale=twScales[i][j]",
  "   local c,s=c0*scale[1],s0*scale[1]",
  "   local m=matrixBasis(0,-s,c,scale[2],0,0,0,c,s,d[1],w.y,w.z)",
  "   local ok",
  "   if w.mesh==2 then ok=component.renderMesh2(m)else ok=component.renderMesh0(m)end",
  "   if ok==false then renderFailures=renderFailures+1 end",
  "  end",
  " end",
  " if twShow and twRoad[1] then twArms() end",
  " for i=0,COUNT-1 do",
  "  local y,z,ty,tz=sample(i+phase)",
  "  for _,d in ipairs(twPlates)do",
  "   local m=matrixBasis(0,ty*d[1],tz*d[1],d[2],0,0,0,tz*d[3],-ty*d[3],d[4],y-tz*d[5],z+ty*d[5])",
  "   if component.renderMesh1(m)==false then renderFailures=renderFailures+1 end",
  "  end",
  " end",
  "end",
  "",
].join("\n");
const rideControl = [
  "-- The offsets are absolute commands in metres. Retain an immutable spring datum.",
  "local twLift={}",
  "local function twZeroControl()",
  " for i=1,N do",
  "  local w=wheels[i]",
  "  w.neutral=w.neutral or w.baseY",
  "  w.baseY=w.neutral;twLift[i]=0",
  " end",
  "end",
  "local function twControl(dt)",
  " local input,ok",
  " if component.getInputLogicSlotComposite then input,ok=component.getInputLogicSlotComposite(0) end",
  " local fields=ok and input and input.float_values or {}",
  " local function value(j)return finite(fields[j]) and clamp(fields[j],-twRange,twRange) or 0 end",
  " local height,pitch,roll=value(1),value(2),value(3)*twSide",
  " for i=1,N do",
  "  local t=twSpan[i]",
  "  if t then",
  "   local target=clamp(height+pitch*t+roll,-twRange,twRange)",
  "   local w=wheels[i]",
  "   twLift[i]=twLift[i]+clamp(target-twLift[i],-dt*.30,dt*.30)",
  "   w.baseY=w.neutral-twLift[i]",
  "  end",
  " end",
  "end",
  "",
].join("\n");
class TextDecoder {
  decode(value) {
    const s = decodeUTF8(value);
    if (typeof s !== "string") throw Error("utf8");
    return s;
  }
}
class TextEncoder {
  encode(s) {
    const encoded = encodeURIComponent(s),
      out = [];
    for (let i = 0; i < encoded.length; i++) {
      if (encoded[i] === "%") {
        out.push(parseInt(encoded.slice(i + 1, i + 3), 16));
        i += 2;
      } else out.push(encoded.charCodeAt(i));
    }
    return Uint8Array.from(out);
  }
}
const structuredClone = (x) => JSON.parse(JSON.stringify(x));

// Normalized component container. The native adapter handles the named envelope.
const utf8 = new TextEncoder();
function concat(parts) {
  const out = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
  let at = 0;
  for (const p of parts) {
    out.set(p, at);
    at += p.length;
  }
  return out;
}
function uint(value, n) {
  const b = new Uint8Array(n);
  new DataView(b.buffer)[n === 2 ? "setUint16" : "setUint32"](0, value, true);
  return b;
}
function packComponent(xml, assets) {
  const entries = Object.entries(assets);
  if (entries.length > 65535) throw Error("Too many assets");
  const payload = concat([
    utf8.encode(xml),
    Uint8Array.of(0),
    uint(entries.length, 2),
    ...entries.flatMap(([name, data]) => {
      if (!name || name.includes("\0")) throw Error("Invalid asset name");
      return [utf8.encode(name), Uint8Array.of(0), uint(data.length, 4), data];
    }),
    Uint8Array.of(0),
  ]);
  return concat([uint(payload.length, 4), payload]);
}
function unpackComponent(bytes) {
  const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes),
    v = new DataView(b.buffer, b.byteOffset, b.byteLength);
  let p = 4;
  if (b.length < 8 || v.getUint32(0, true) !== b.length - 4) throw Error("Invalid component size");
  function string() {
    const end = b.indexOf(0, p);
    if (end < 0) throw Error("Unterminated string");
    const s = new TextDecoder().decode(b.subarray(p, end));
    p = end + 1;
    return s;
  }
  const xml = string();
  if (!xml.includes("<definition")) throw Error("Not a compiled definition");
  const count = v.getUint16(p, true);
  p += 2;
  const assets = {};
  for (let i = 0; i < count; i++) {
    const name = string();
    const n = v.getUint32(p, true);
    p += 4;
    if (p + n > b.length) throw Error("Truncated asset");
    assets[name] = b.slice(p, p + n);
    p += n;
  }
  if (p !== b.length - 1 || b[p] !== 0) throw Error("Unexpected component trailer");
  return { xml, assets };
}

// Align the belt inner edge with the solid origin voxel vehicle-side face (+0.125 m).
function beltCenterX(width) {
  return 0.125 - width / 2;
}
function mountedWheels(wheels, width) {
  const dx = beltCenterX(width);
  return wheels.map((w) => ({ ...w, x: w.x + dx }));
}

function ordered(wheels) {
  return [
    ...wheels.filter((w) => w.role === "road").sort((a, b) => a.z - b.z),
    ...wheels.filter((w) => w.role === "drive" || w.role === "idler").sort((a, b) => a.z - b.z),
    ...wheels.filter((w) => w.role === "return"),
  ];
}
function validate(wheels, discs = wheels, free = false) {
  if (wheels.length > 32) throw Error("描画負荷を抑えるため、この版は輪32個までです");
  const n = wheels.filter((w) => w.role === "road").length;
  if (n < 2) throw Error("転輪を2個以上配置してください");
  for (const role of ["drive", "idler"])
    if (wheels.filter((w) => w.role === role).length !== 1)
      throw Error("駆動輪と誘導輪はそれぞれ1個必要です");
  for (const w of wheels)
    if (
      ![w.z, w.y, w.r, w.travel, w.x, w.width].every(Number.isFinite) ||
      w.r < 0.08 ||
      w.r > 2 ||
      Math.abs(w.z) > 15 ||
      Math.abs(w.y) > 5 ||
      w.travel < 0 ||
      w.travel > 1.5 ||
      w.width < 0.05 ||
      w.width > 2 ||
      Math.abs(w.x) > 2
    )
      throw Error("位置・半径・ストロークが範囲外です");
  const ws = ordered(wheels),
    drive = ws[n],
    idler = ws[n + 1];
  if (!free && (drive.z >= ws[0].z || idler.z <= ws[n - 1].z)) throw Error("outside ends");
  wheels = discs;
  for (let i = 0; i < wheels.length; i++)
    for (let j = i + 1; j < wheels.length; j++)
      if (
        Math.abs(wheels[i].x - wheels[j].x) < (wheels[i].width + wheels[j].width) / 2 - 0.005 &&
        Math.hypot(wheels[i].z - wheels[j].z, wheels[i].y - wheels[j].y) <
          wheels[i].r + wheels[j].r - 0.015
      )
        throw Error("overlap " + (wheels[i].owner ?? i) + " " + (wheels[j].owner ?? j));
  return ws;
}
// Same support envelope as drapePath for components without a custom route.
function sagLua(sag) {
  return `   if n.y>0 and bz<az then
    local depth=math.min(${sag},(az-bz)*.25)
    local steps=math.min(160,math.max(2,math.ceil((az-bz)/.04)))
    local left,right=math.huge,-math.huge
    for _,w in ipairs(wheels)do left=math.min(left,w.z);right=math.max(right,w.z)end
    depth=math.min(depth,${sag}*math.min(1,(az-bz)/math.max(.04,right-left))^2)
    local knots,rise={0},{[0]=0}
    local top=1
    for j=1,steps do
     local lift=0
     if j<steps then
      local t=j/steps;local z=az+(bz-az)*t;local flat=ay+(by-ay)*t
      local y=flat-4*depth*t*(1-t)
      for _,w in ipairs(wheels)do
       local x=z-w.z
       if math.abs(x)<w.r and w.y<=flat then lift=math.max(lift,w.y+math.sqrt(w.r*w.r-x*x)-y)end
      end
     end
     if j==steps or lift>0 then
      while top>=2 do
       local l,r=knots[top-1],knots[top]
       if (rise[r]-rise[l])*(j-r)>(lift-rise[r])*(r-l) then break end
       top=top-1
      end
      top=top+1;knots[top]=j;rise[j]=lift
     end
    end
    local pz,py=az,ay
    for k=2,top do
     local l,r=knots[k-1],knots[k];local slope=(rise[r]-rise[l])/(r-l)
     for j=l+1,r do
      local t=j/steps;local z=az+(bz-az)*t
      local y=ay+(by-ay)*t-4*depth*t*(1-t)+rise[l]+slope*(j-l)
      line(pz,py,z,y);pz,py=z,y
     end
    end
   else line(az,ay,bz,by) end`;
}

function readMesh(b) {
  const d = new DataView(b.buffer, b.byteOffset, b.byteLength),
    n = d.getUint16(8, true),
    v = [];
  for (let i = 0; i < n; i++) {
    const p = 14 + i * 28;
    v.push([
      d.getFloat32(p, true),
      d.getFloat32(p + 4, true),
      d.getFloat32(p + 8, true),
      ...b.slice(p + 12, p + 16),
      d.getFloat32(p + 16, true),
      d.getFloat32(p + 20, true),
      d.getFloat32(p + 24, true),
    ]);
  }
  const at = 14 + n * 28,
    count = d.getUint32(at, true),
    indices = Array.from({ length: count }, (_, i) => d.getUint16(at + 4 + 2 * i, true));
  return { v, indices, header: b.slice(0, 14) };
}
function mergeMeshes(parts) {
  const vertices = [],
    indices = [];
  for (const { mesh, m } of parts) {
    const base = vertices.length;
    for (const v of mesh.v) {
      const p = v.slice(0, 3),
        n = v.slice(7);
      const vec = (q) => [0, 1, 2].map((i) => m[i] * q[0] + m[4 + i] * q[1] + m[8 + i] * q[2]);
      const normal = vec(n),
        l = Math.hypot(...normal) || 1;
      vertices.push([
        ...vec(p).map((v, i) => v + m[12 + i]),
        ...v.slice(3, 7),
        ...normal.map((v) => v / l),
      ]);
    }
    indices.push(...mesh.indices.map((i) => i + base));
  }
  if (vertices.length > 65535)
    throw Error("エディタ用メッシュが頂点数上限を超えました。輪を減らすか履帯を短くしてください");
  const out = new Uint8Array(14 + vertices.length * 28 + 4 + indices.length * 2 + 60),
    d = new DataView(out.buffer);
  out.set(parts[0].mesh.header);
  d.setUint16(8, vertices.length, true);
  let at = 14;
  for (const v of vertices) {
    v.slice(0, 3).forEach((x, i) => d.setFloat32(at + i * 4, x, true));
    out.set(v.slice(3, 7), at + 12);
    v.slice(7).forEach((x, i) => d.setFloat32(at + 16 + i * 4, x, true));
    at += 28;
  }
  d.setUint32(at, indices.length, true);
  at += 4;
  for (const i of indices) {
    d.setUint16(at, i, true);
    at += 2;
  }
  d.setUint16(at, 1, true);
  at += 2;
  d.setUint32(at, 0, true);
  at += 4;
  d.setUint32(at, indices.length, true);
  at += 8;
  for (const fn of [Math.min, Math.max])
    for (let i = 0; i < 3; i++) {
      let bound = vertices[0][i];
      for (const v of vertices) bound = fn(bound, v[i]);
      d.setFloat32(at, bound, true);
      at += 4;
    }
  d.setUint16(at, 0, true);
  d.setUint16(at + 2, 4, true);
  at += 4;
  out.set(new TextEncoder().encode("ID18"), at);
  at += 4;
  for (let i = 0; i < 3; i++) {
    d.setFloat32(at, 1, true);
    at += 4;
  }
  d.setUint16(at, 0, true);
  at += 2;
  return out.slice(0, at);
}
const matrix = (x, y, z, sy = 1, width = 1) => [0, 0, sy, 0, width, 0, 0, 0, 0, sy, 0, 0, x, y, z, 1];
function hullPath(wheels) {
  const pts = [];
  for (const w of wheels)
    for (let i = 0; i < 64; i++) {
      const a = (i * Math.PI) / 32;
      pts.push({ z: w.z + w.r * Math.cos(a), y: w.y + w.r * Math.sin(a) });
    }
  pts.sort((a, b) => a.z - b.z || a.y - b.y);
  const cross = (a, b, c) => (b.z - a.z) * (c.y - a.y) - (b.y - a.y) * (c.z - a.z);
  const half = (ps) => {
    const h = [];
    for (const p of ps) {
      while (h.length > 1 && cross(h.at(-2), h.at(-1), p) <= 0) h.pop();
      h.push(p);
    }
    return h;
  };
  return [...half(pts).slice(0, -1), ...half([...pts].reverse()).slice(0, -1)];
}
// Subtract the free parabola before fitting a taut upper envelope.
// Lift only at supporting points and interpolate between them (Lua twFit).
function drapePath(points, ws, depth, spacing) {
  if (!(depth > 0)) return points;
  const zs = ws.map((w) => w.z),
    width = Math.max(0.04, Math.max(...zs) - Math.min(...zs));
  const out = [];
  for (let i = 0; i < points.length; i++) {
    const a = points[i],
      b = points[(i + 1) % points.length];
    out.push(a);
    const span = a.z - b.z;
    if (span <= 0.04) continue;
    const n = Math.min(160, Math.ceil(span / spacing)),
      h = Math.min(depth * Math.min(1, span / width) ** 2, span * 0.25);
    const knots = [0],
      rise = [0],
      start = out.length - 1;
    for (let j = 1; j <= n; j++) {
      const t = j / n,
        z = a.z - span * t,
        flat = a.y + (b.y - a.y) * t,
        y = flat - 4 * h * t * (1 - t);
      let lift = 0;
      if (j < n) {
        out.push({ z, y });
        for (const w of ws) {
          const x = z - w.z;
          if (Math.abs(x) < w.r && w.y <= flat)
            lift = Math.max(lift, w.y + Math.sqrt(w.r * w.r - x * x) - y);
        }
        if (!lift) continue;
      }
      rise[j] = lift;
      while (knots.length >= 2) {
        const l = knots[knots.length - 2],
          r = knots[knots.length - 1];
        if ((rise[r] - rise[l]) * (j - r) > (lift - rise[r]) * (r - l)) break;
        knots.pop();
      }
      knots.push(j);
    }
    for (let k = 1; k < knots.length; k++) {
      const l = knots[k - 1],
        r = knots[k],
        slope = (rise[r] - rise[l]) / (r - l);
      for (let j = l + 1; j <= r && j < n; j++) out[start + j].y += rise[l] + slope * (j - l);
    }
  }
  return out;
}
function sagPath(wheels, sag = 0) {
  return drapePath(hullPath(wheels), wheels, sag, 0.04);
}
// Match the 96 support directions and tie order in twBuildPath.
function sampledRim(ws) {
  return Array.from({ length: 96 }, (_, k) => {
    const dz = Math.cos((k * Math.PI) / 48),
      dy = Math.sin((k * Math.PI) / 48);
    let best = -Infinity,
      w;
    for (const v of ws) {
      const d = v.z * dz + v.y * dy + v.r;
      if (d > best) {
        best = d;
        w = v;
      }
    }
    return { z: w.z + w.r * dz, y: w.y + w.r * dy };
  });
}
// Guide numbers increase along the belt. Normalize traversal to positive
// winding so a reversed user sequence retains the same drive direction.
function wheelOrder(ws) {
  const list = ws
    .map((w, i) => i)
    .filter((i) => ws[i].rank)
    .sort((i, j) => ws[i].rank - ws[j].rank);
  if (list.length < 2 || new Set(list.map((i) => ws[i].rank)).size !== list.length) return null;
  let area = 0;
  for (let j = 0; j < list.length; j++) {
    const a = ws[list[j]],
      b = ws[list[(j + 1) % list.length]];
    area += a.z * b.y - b.z * a.y;
  }
  if (area < 0) list.reverse();
  return list;
}
function tangentLoop(ws, order) {
  const n = order.length,
    via = order.map((i) => ws[i]);
  const turns = via.map((b, i) => {
    const a = via[(i + n - 1) % n],
      c = via[(i + 1) % n];
    return (b.z - a.z) * (c.y - b.y) - (b.y - a.y) * (c.z - b.z) < -1e-7 ? -1 : 1;
  });
  const edges = via.map((a, i) => {
    const b = via[(i + 1) % n],
      dz = b.z - a.z,
      dy = b.y - a.y,
      d = Math.hypot(dz, dy);
    const dr = a.r * turns[i] - b.r * turns[(i + 1) % n];
    if (d <= Math.abs(dr) + 1e-7) throw Error("接線を引けない輪があります");
    return Math.atan2(dy, dz) - Math.acos(dr / d);
  });
  const pts = [];
  for (let j = 0; j < n; j++) {
    const w = via[j],
      a = edges[(j + n - 1) % n];
    let span = (edges[j] - a + Math.PI * 4) % (Math.PI * 2);
    if (n > 2 && span > Math.PI + 1e-7) span -= Math.PI * 2;
    const m = Math.max(1, Math.ceil(Math.abs(span) * 16));
    for (let k = 0; k <= m; k++) {
      const theta = a + (span * k) / m + (turns[j] < 0 ? Math.PI : 0);
      pts.push({ z: w.z + w.r * Math.cos(theta), y: w.y + w.r * Math.sin(theta) });
    }
  }
  return pts;
}
function routePath(plan, sag, strict = false) {
  const ws = plan.axes;
  let points = null;
  if (plan.mode === 2) {
    const order = wheelOrder(ws);
    if (order) {
      try {
        points = tangentLoop(ws, order);
      } catch (e) {
        if (strict) throw e;
      }
    }
    if (strict && !points) throw Error("経路番号を重複なく2点以上指定してください");
  }
  const depth = sag * (1 - plan.tension / 100);
  if (!points) points = depth > 0 ? sampledRim(ws) : hullPath(ws);
  return drapePath(points, ws, depth, 0.05);
}
// The 68 mm body excludes the inward guide tooth. Keep the inside face fixed.
function plateFrames(plan, width, x, y, z, ty, tz) {
  const h = plan.depth / 0.068,
    shift = 0.0293 * (h - 1),
    scale = (plan.pitch / 0.28) * (plan.link === 1 ? 0.82 : 1);
  const parts = plan.link === 2 ? 2 : 1;
  return Array.from({ length: parts }, (_, k) => [
    0,
    ty * scale,
    tz * scale,
    0,
    (width / 0.25) * (parts === 2 ? 0.47 : 1),
    0,
    0,
    0,
    0,
    tz * h,
    -ty * h,
    0,
    x + (parts === 2 ? (k - 0.5) * width * 0.53 : 0),
    y - tz * shift,
    z + ty * shift,
    1,
  ]);
}
// Stock roller: Y is the 190 mm axial dimension, X/Z form its round rim.
// Place the widest tube (110 mm) inside the vehicle-side face at X=125 mm.
const armLane = 0.065;
function armFrames(plan, side = 1) {
  const s = plan?.suspension;
  if (!s?.arms) return [];
  const frames = [],
    roads = plan.axes.filter((a) => !a.kind);
  for (const w of roads) {
    const d = plan.packs[plan.axes.indexOf(w)].at(-1);
    const x = side * (beltCenterX(plan.beltWidth) + d.x),
      inner = side * armLane,
      length = Math.abs(inner - x);
    if (length > 0.001) frames.push(matrix((x + inner) * 0.5, w.y, w.z, 0.15, (length + 0.024) / 0.19));
  }
  function bar(z, y, b, a, t) {
    const dz = b - z,
      dy = a - y,
      length = Math.hypot(dz, dy);
    if (length < 0.0001) return;
    const radial = t / 0.65,
      k = radial / length;
    // The stock end faces are at -95.355 mm and +94.645 mm.
    const center = 0.5 + 0.000355 / 0.19;
    frames.push([
      radial,
      0,
      0,
      0,
      0,
      dy / 0.19,
      dz / 0.19,
      0,
      0,
      -dz * k,
      dy * k,
      0,
      side * armLane,
      y + dy * center,
      z + dz * center,
      1,
    ]);
  }
  for (let j = 0; j < roads.length; j++) {
    const w = roads[j],
      v = roads[j + 1];
    if (s.motion === 2 && v && w.group === v.group && v.z - w.z > 0.001) {
      const z = (v.z + w.z) * 0.5,
        y = (v.y + w.y) * 0.5;
      bar(w.z, w.y, v.z, v.y, 0.11);
      bar(z, y + s.radius * 0.65, z, y, 0.095);
      j++;
    } else if (s.motion === 1) {
      const theta = (w.angle * Math.PI) / 180,
        sn = Math.sin(theta),
        cs = Math.cos(theta);
      const r = Math.max(s.radius, (w.travel + s.range + 0.001) / (1 - Math.abs(sn)));
      bar(w.z - s.sign * r * cs, w.y + s.sign * r * sn, w.z, w.y, 0.086);
    } else bar(w.z - s.sign * s.radius * 0.8, w.y + s.radius * 0.6, w.z, w.y, 0.086);
  }
  return frames;
}
// The serialized placement ghost is a single uint16-indexed mesh. The
// workbench and driving Lua use the individual, full-resolution slots.
// For a large ghost use a beveled shoe and a central guide tooth per link.
function compactShoe(source) {
  const v = [],
    indices = [];
  function face(points, c) {
    const [a, b, d] = points;
    const [x, y, z] = b.map((t, i) => t - a[i]),
      [u, h, w] = d.map((t, i) => t - a[i]);
    const n = [y * w - z * h, z * u - x * w, x * h - y * u],
      l = Math.hypot(...n),
      start = v.length;
    for (const p of points) v.push([...p, c, c, c, 255, ...n.map((t) => t / l)]);
    for (let i = 2; i < points.length; i++) indices.push(start, start + i, start + i - 1);
  }
  // Counterclockwise in local X/Z as observed from -Y.
  function extrude(profile, width, c) {
    const a = profile.map(([x, z]) => [x, -width, z]),
      b = profile.map(([x, z]) => [x, width, z]);
    face(a, c);
    face(b.slice().reverse(), c);
    for (let i = 0; i < a.length; i++) {
      const j = (i + 1) % a.length;
      face([a[i], b[i], b[j], a[j]], c);
    }
  }
  extrude(
    [
      [-0.145, -0.039],
      [0.116, -0.039],
      [0.136, -0.016],
      [0.121, 0.029],
      [-0.134, 0.029],
      [-0.165, -0.012],
    ],
    0.125,
    58
  );
  extrude(
    [
      [-0.056, 0.029],
      [0.045, 0.029],
      [0.022, 0.121],
      [-0.029, 0.121],
    ],
    0.022,
    86
  );
  return { v, indices, header: source.header };
}
// A shaft or an extra disc can also consume a full roller in the preview.
// Use a closed dodecagonal rim only if the shoe substitution isn't enough.
function compactRim(source) {
  const v = [],
    indices = [],
    n = 12;
  for (let k = 0; k < 2; k++)
    for (let i = 0; i < n; i++) {
      const a = (i * 2 * Math.PI) / n,
        x = Math.cos(a),
        z = Math.sin(a);
      v.push([0.297 * x, k ? 0.095 : -0.095, 0.297 * z, 86, 86, 86, 255, x, 0, z]);
    }
  for (let i = 0; i < n; i++) {
    const j = (i + 1) % n;
    indices.push(i, j, n + i, n + i, j, n + j);
    if (i >= 2) indices.push(0, i, i - 1, n, n + i - 1, n + i);
  }
  return { v, indices, header: source.header };
}
function fitPlacementGhost(parts, link, roller) {
  // Leave headroom for Lua, named v1 envelope, sound and three stock meshes
  // inside the SWML 2 MB component budget. Never drop a wheel or shoe.
  const budget = 1450000;
  const cost = () =>
    parts.reduce((sum, p) => sum + p.mesh.v.length * 28 + p.mesh.indices.length * 2, 78);
  if (cost() <= budget) return;
  const shoe = compactShoe(link);
  for (const p of parts) if (p.mesh === link && link.v.length > shoe.v.length) p.mesh = shoe;
  if (cost() <= budget) return;
  const rim = compactRim(roller);
  for (const p of parts) if (p.mesh === roller && roller.v.length > rim.v.length) p.mesh = rim;
  if (cost() > budget) throw Error("placement size");
}
function previewMesh(
  wheels,
  beltWidth,
  assets,
  sag = 0,
  discs = wheels,
  pitch = 0.28,
  plan = null,
  fitGhost = false
) {
  const roller = readMesh(assets["stock_roller.mesh"]),
    drive = readMesh(assets["stock_drive.mesh"]),
    link = readMesh(assets["stock_link.mesh"]);
  const parts = mountedWheels(plan?.advanced ? discs.concat(plan.details) : discs, beltWidth).map(
    (w) => ({
      mesh: w.role === "drive" ? drive : roller,
      m: matrix(
        w.x,
        w.y,
        w.z,
        w.r / (w.role === "drive" ? 0.338 : 0.325),
        w.width / (w.role === "drive" ? 0.21 : 0.19)
      ),
    })
  );
  for (const m of armFrames(plan)) parts.push({ mesh: roller, m });
  const path = plan?.advanced ? routePath(plan, sag, true) : sagPath(wheels, sag),
    segments = path
      .map((a, i) => {
        const b = path[(i + 1) % path.length];
        return { a, b, l: Math.hypot(b.z - a.z, b.y - a.y) };
      })
      .filter((e) => e.l > 1e-10),
    total = segments.reduce((v, s) => v + s.l, 0),
    count = Math.max(1, Math.round(total / pitch));
  for (let i = 0; i < count; i++) {
    let t = (i * total) / count;
    let s = segments[0];
    for (const a of segments) {
      s = a;
      if (t <= a.l) break;
      t -= a.l;
    }
    const f = t / s.l,
      dy = (s.b.y - s.a.y) / s.l,
      dz = (s.b.z - s.a.z) / s.l;
    if (plan?.advanced) {
      for (const m of plateFrames(
        plan,
        beltWidth,
        beltCenterX(beltWidth),
        s.a.y + (s.b.y - s.a.y) * f,
        s.a.z + (s.b.z - s.a.z) * f,
        dy,
        dz
      ))
        parts.push({ mesh: link, m });
      continue;
    }
    parts.push({
      mesh: link,
      m: [
        0,
        dy * (pitch / 0.28),
        dz * (pitch / 0.28),
        0,
        beltWidth / 0.25,
        0,
        0,
        0,
        0,
        dz,
        -dy,
        0,
        beltCenterX(beltWidth),
        s.a.y + (s.b.y - s.a.y) * f,
        s.a.z + (s.b.z - s.a.z) * f,
        1,
      ],
    });
  }
  if (fitGhost) fitPlacementGhost(parts, link, roller);
  return mergeMeshes(parts);
}

// The three render slots have independent dimensions. Keep these in mesh-local
// order (travel/width/depth for links, radial/width/radial for wheels).
const fitNames = ["stock_roller.mesh", "stock_link.mesh", "stock_drive.mesh"];
const fitTag = /^-- TW-fit-v1 (\[[^\r\n]+\])\n/m;
function trackFit(lua) {
  const tag = lua.match(fitTag);
  if (!tag) {
    if (lua.includes("-- TW-fit-")) throw Error("unsupported mesh fit");
    return null;
  }
  const fit = JSON.parse(tag[1]);
  if (
    !Array.isArray(fit) ||
    fit.length !== 3 ||
    fit.some(
      (item) =>
        !Array.isArray(item) ||
        item.length !== 2 ||
        !Array.isArray(item[0]) ||
        item[0].length !== 3 ||
        item[0].some((x) => !Number.isFinite(x) || x < 0.01 || x > 32) ||
        typeof item[1] !== "string" ||
        !/^[a-f0-9]*$/.test(item[1]) ||
        item[1].length % 2
    )
  )
    throw Error("invalid mesh fit");
  return fit;
}
function resizeAsset(bytes, dim, undo = false) {
  if (dim.every((v) => v === 1)) return bytes.slice();
  const out = bytes.slice(),
    d = new DataView(out.buffer, out.byteOffset, out.length);
  const n = d.getUint16(8, true),
    idx = 14 + n * 28,
    tail = idx + 4 + d.getUint32(idx, true) * 2;
  if (!n || d.getUint16(tail, true) !== 1 || tail + 38 > out.length)
    throw Error("invalid workshop mesh");
  const read = (i) => d.getFloat32(i, true),
    put = (i, v) => d.setFloat32(i, v, true);
  const mul = (x, k) => (undo ? x / dim[k] : x * dim[k]);
  for (let p = 14; p < idx; p += 28) {
    for (let k = 0; k < 3; k++) put(p + k * 4, mul(read(p + k * 4), k));
    // Normals use the inverse transpose, with the original unit length restored.
    const nx = read(p + 16) * (undo ? dim[0] : 1 / dim[0]);
    const ny = read(p + 20) * (undo ? dim[1] : 1 / dim[1]);
    const nz = read(p + 24) * (undo ? dim[2] : 1 / dim[2]);
    const mag = Math.sqrt(nx * nx + ny * ny + nz * nz) || 1;
    put(p + 16, nx / mag);
    put(p + 20, ny / mag);
    put(p + 24, nz / mag);
  }
  for (let k = 0; k < 6; k++) put(tail + 14 + 4 * k, mul(read(tail + 14 + 4 * k), k % 3));
  return out;
}
// Store only lost float bytes. Repeated changes of width or diameter always
// start from the exact input asset, without another mesh slot or sidecar.
function sourceMeshes(assets, fit) {
  if (!fit) return assets;
  const original = { ...assets };
  for (const [i, name] of fitNames.entries()) {
    const [dim, patch] = fit[i],
      bytes = resizeAsset(assets[name], dim, true);
    const d = new DataView(bytes.buffer, bytes.byteOffset, bytes.length);
    const end = 14 + 28 * d.getUint16(8, true),
      bounds = end + 18 + 2 * d.getUint32(end, true);
    let offset = 0;
    for (let j = 0; j < patch.length; ) {
      const delta = parseInt(patch.slice(j, j + 2), 16);
      j += 2;
      offset += delta;
      if (delta === 255) continue;
      const word = (offset - 14) % 28;
      if (
        j + 2 > patch.length ||
        offset >= bytes.length ||
        !(
          (offset >= 14 && offset < end && (word < 12 || word >= 16)) ||
          (offset >= bounds && offset < bounds + 24)
        )
      )
        throw Error("mesh restore offset");
      bytes[offset] = parseInt(patch.slice(j, j + 2), 16);
      j += 2;
    }
    original[name] = bytes;
  }
  return original;
}
function fitTrackMeshes(assets, plan) {
  // Only actual wheels in slot 0 participate. plan.discs includes the other
  // discs on each axle and active returns, but no caps or suspension parts.
  // For q = radius / width, the worst axis ratio is max(qMax / q0, q0 / qMin).
  // Taking geometric means of both dimensions gives q0 = sqrt(qMin * qMax).
  const discs = plan.discs.filter((w) => w.role !== "drive");
  let low = discs[0],
    high = discs[0];
  for (const w of discs) {
    const q = w.r / w.width,
      lo = low.r / low.width,
      hi = high.r / high.width;
    if (q < lo || (q === lo && w.r < low.r)) low = w;
    if (q > hi || (q === hi && w.r > high.r)) high = w;
  }
  const roller = { r: Math.sqrt(low.r * high.r), width: Math.sqrt(low.width * high.width) };
  const drive = plan.discs.find((w) => w.role === "drive");
  const plate = plateFrames(plan, plan.beltWidth, 0, 0, 0, 0, 1)[0];
  const dims = [
    [roller.r / 0.325, roller.width / 0.19, roller.r / 0.325],
    [plate[2], plate[4], plate[9]],
    [drive.r / 0.338, drive.width / 0.21, drive.r / 0.338],
  ];
  return fitNames.map((name, i) => {
    const original = assets[name],
      dim = dims[i];
    const scaled = resizeAsset(original, dim),
      reverse = resizeAsset(scaled, dim, true);
    let patch = "",
      last = 0;
    for (let j = 0; j < original.length; j++)
      if (original[j] !== reverse[j]) {
        while (j - last >= 255) {
          patch += "ff";
          last += 255;
        }
        patch += (j - last).toString(16).padStart(2, "0") + original[j].toString(16).padStart(2, "0");
        last = j;
      }
    assets[name] = scaled;
    return [dim, patch];
  });
}

// Drive Hub v1. Keep the +X pipe face at 125 mm. Only move the visual
// housing and shaft. X mirroring of this static asset is handled by the game.
function mountAtDepth(template, depth) {
  const stock = readMesh(template);
  // Retain the original housing proportions until the shaft needs the space.
  const housing = Math.min(1, depth / 0.215);
  for (const v of stock.v) {
    const distance = 0.125 - v[0];
    v[0] = distance > 0.3 ? 0.125 - depth : 0.125 - distance * housing;
    v[7] /= housing; // inverse transpose, normalized by mergeMeshes
  }
  return mergeMeshes([{ mesh: stock, m: [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1] }]);
}
function driveHubFrame(template, width, discs, existing = null) {
  const drive = discs.filter((w) => w.role === "drive");
  if (!drive.length || !(width > 0)) throw Error("Missing drive geometry");
  // Terminate inside the outside disc, including per-disc offsets.
  const depth = Math.max(0.005, ...drive.map((w) => width / 2 - w.x));
  if (!Number.isFinite(depth)) throw Error("Invalid drive depth");
  const next = mountAtDepth(template, depth);
  if (!existing) return next;
  if (existing.length !== next.length) return existing;
  if (existing.every((b, i) => b === next[i])) return existing;
  // Accept only the original v1 mount or a previous fit of that mount.
  // Preserve user replacements, even those with the same number of vertices.
  const original = mountAtDepth(
    template,
    0.125 - readMesh(template).v.reduce((m, v) => Math.min(m, v[0]), 0)
  );
  if (existing.every((b, i) => b === original[i])) return next;
  const priorDepth =
    0.125 - new DataView(existing.buffer, existing.byteOffset).getFloat32(existing.length - 46, true);
  if (!(priorDepth > 0.004 && priorDepth < 4)) return existing;
  const prev = mountAtDepth(template, priorDepth);
  // Recovered depth has been rounded to float32. Compare only mesh floats
  // with tolerance, and check topology, colors and metadata byte for byte.
  const a = new DataView(existing.buffer, existing.byteOffset),
    b = new DataView(prev.buffer, prev.byteOffset);
  const end = 14 + b.getUint16(8, true) * 28;
  for (let i = 0; i < prev.length; ) {
    if (i >= 14 && i < end && (i - 14) % 28 !== 12 && ((i - 14) % 28 < 12 || (i - 14) % 28 >= 16)) {
      if (!(Math.abs(a.getFloat32(i, true) - b.getFloat32(i, true)) < 1e-6)) return existing;
      i += 4;
    } else if (existing[i] !== prev[i]) return existing;
    else i++;
  }
  return next;
}

function mirrorMeshX(bytes) {
  const mesh = readMesh(bytes);
  for (let i = 0; i < mesh.indices.length; i += 3)
    [mesh.indices[i + 1], mesh.indices[i + 2]] = [mesh.indices[i + 2], mesh.indices[i + 1]];
  return mergeMeshes([{ mesh, m: [-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1] }]);
}

// The first 194 doubles and the initial output tables remain compatible with
// legacy callers. A separate block stores per-axle settings, never extra contacts.
const optSize = 719,
  axlesAt = 68,
  rowStart = 194 + optSize;
// Offsets are double indices in AxleOptions (src/shared.h), not byte offsets.
const axleField = Object.freeze({
  hasSuspensionPort: 621,
  trackShare: 624,
  loadCenter: 625,
  antiPitch: 626,
  springHeight: 627,
  firstDroop: 628,
  holdHeight: 658,
  firstHeldTravel: 659,
});
const axleTag = /^-- TW-axles-v1 (\[[^\r\n]*\])\r?\n/m;
function originalOptions(src, drive, idler) {
  const a = Array(optSize).fill(0);
  a.splice(0, 10, drive.r, drive.width, drive.x, 0, idler.r, idler.width, idler.x, 0, 0, 0.28);
  const tag = src.lua.match(axleTag);
  if (tag) {
    if (tag[1].length > 24000) throw Error("axle data");
    const records = JSON.parse(tag[1]);
    if (!Array.isArray(records) || records.length > optSize) throw Error("axle data");
    for (const item of records) {
      if (!Array.isArray(item) || item.length !== 2) throw Error("axle field");
      const [i, v] = item;
      if (!Number.isInteger(i) || i < 0 || i >= optSize || (i < 7 && i !== 3) || !Number.isFinite(v))
        throw Error("axle field");
      a[i] = v;
    }
  } else if (src.lua.includes("-- TW-axles-")) throw Error("unrecognized axles");
  // Derived from the original definition, never from user metadata.
  if (!tag && src.lua.includes("local hubPending=true")) a[axleField.springHeight] = 1;
  a[axleField.hasSuspensionPort] = Number(!!src.b?.xml?.includes('label="Suspension Control"'));
  return a;
}
function axleLayout(wheels, n, opts, width) {
  if (
    opts.length !== optSize ||
    !opts.every(Number.isFinite) ||
    opts[3] < 0 ||
    opts[3] > 20 ||
    (opts[3] && Math.abs(opts[1] - width * opts[3]) > 1e-8) ||
    opts[9] < 0.1 ||
    opts[9] > 0.6 ||
    ![0, 1].includes(opts[10]) ||
    ![0, 1].includes(opts[11])
  )
    throw Error("axle options");
  const [share, shift, pitchPct, springHeight] = opts.slice(axleField.trackShare, axleField.firstDroop);
  if (
    !Number.isInteger(share) ||
    share < 0 ||
    share > 100 ||
    Math.abs(shift) > 5 ||
    !Number.isInteger(pitchPct) ||
    pitchPct < 0 ||
    pitchPct > 100 ||
    ![0, 1].includes(springHeight) ||
    opts.slice(axleField.firstDroop, axleField.holdHeight).some((m) => m && (m < 1 || m > 2.4800001)) ||
    ![0, 1].includes(opts[axleField.holdHeight]) ||
    opts.slice(axleField.firstHeldTravel).some((m) => m < 0 || m > 1.4800001)
  )
    throw Error("support settings");
  const [mode, depth, tension, dynamic, link, rim] = opts.slice(218, 224);
  const boundedInt = (v, max) => Number.isInteger(v) && v >= 0 && v <= max;
  if (
    ![mode, link, rim].every((v) => boundedInt(v, 2)) ||
    (depth && (depth < 0.02 || depth > 0.16)) ||
    tension < 0 ||
    tension > 100 ||
    dynamic < 0 ||
    dynamic > 100
  )
    throw Error("route options");
  const first = [],
    extra = [],
    counts = [],
    gaps = [],
    springs = [],
    damping = [],
    axes = [],
    packs = [];
  const [motion, arms, radius, reverse, limit, hold, range, port, takeUp, rate] = opts.slice(614);
  if (
    !boundedInt(motion, 2) ||
    ![arms, reverse, hold, port].every((v) => boundedInt(v, 1)) ||
    (radius && (radius < 0.1 || radius > 3)) ||
    (limit && !boundedInt(limit, 60)) ||
    (range && (range < 0.01 || range > 0.5)) ||
    takeUp < 0 ||
    takeUp > 0.25 ||
    rate < 0 ||
    rate > 1000
  )
    throw Error("suspension options");
  const suspension = {
    motion,
    arms,
    takeUp: takeUp || 0.08,
    rate: rate || 100,
    radius: radius || 0.55,
    sign: reverse ? -1 : 1,
    limit: limit || 22,
    hold,
    range: port ? range || 0.15 : 0,
  };
  const advanced = opts.slice(218, 616).some(Boolean) || !!hold;
  for (let i = 0; i < wheels.length; i++) {
    const w = wheels[i],
      j = i < n ? axlesAt + i * 5 : i < n + 2 ? 7 : 12 + (i - n - 2) * 2;
    const copies = w.role === "drive" ? 1 : opts[j] || 1,
      gap = w.role === "drive" ? 0 : opts[j + 1];
    if (!Number.isInteger(copies) || copies < 1 || copies > 4 || gap < 0 || gap > 2)
      throw Error("disc count or gap");
    if (i < n) {
      const k = opts[j + 2],
        d = opts[j + 3];
      if (
        (k && (!Number.isInteger(k) || k < 10 || k > 500)) ||
        !Number.isInteger(d) ||
        d < -1 ||
        d > 500 ||
        ![0, 1].includes(opts[j + 4])
      )
        throw Error("axle ride");
      springs.push(opts[axleField.holdHeight] ? 0 : k);
      damping.push(d);
    }
    counts.push(copies);
    gaps.push(gap);
    const base = 254 + i * 12;
    const [kind, angle, group, rank] =
      i < n
        ? opts.slice(base, base + 4)
        : [
            i < n + 2 ? 1 : 2,
            0,
            0,
            opts[w.role === "drive" ? 224 : w.role === "idler" ? 225 : 226 + i - n - 2],
          ];
    if (!boundedInt(kind, 2) || !boundedInt(group, 8) || Math.abs(angle) > 60 || !boundedInt(rank, 99))
      throw Error("axis role");
    const pack = [];
    for (let t = 0; t < copies; t++) {
      const r = (i < n ? opts[base + 4 + t * 2] / 2 : 0) || w.r;
      const width = (i < n ? opts[base + 5 + t * 2] : 0) || w.width;
      if (r < 0.08 || r > 2 || width < 0.05 || width > 2) throw Error("disc size");
      pack.push({
        ...w,
        r,
        width,
        owner:
          w.role === "drive"
            ? wheels.length - 2
            : w.role === "idler"
              ? wheels.length - 1
              : i < n
                ? i
                : i - 2,
      });
    }
    let edge = w.x - (pack.reduce((s, d) => s + d.width, 0) + (copies - 1) * gap) / 2;
    for (const [t, d] of pack.entries()) {
      d.x = advanced ? edge + d.width / 2 : w.x + (t - (copies - 1) / 2) * (w.width + gap);
      edge += d.width + gap;
      if (Math.abs(d.x) > 2) throw Error("disc outside limits");
      (t ? extra : first).push(d);
    }
    packs.push(pack);
    axes.push({ ...w, r: Math.max(...pack.map((d) => d.r)), kind, angle, group, rank });
  }
  const sprung = axes.filter((w) => w.kind === 0).length,
    fixed = axes.filter((w) => w.kind === 1).length;

  const discs = first.concat(extra);
  // The snap target and belt follow the largest disc. Decorative hubs never add a contact.
  const details = [];
  if (rim)
    for (let i = 0; i < n; i++) {
      const w = axes[i],
        d = rim === 1 ? packs[i][0] : packs[i].at(-1);
      const cap = Math.min(0.035, d.width * 0.24);
      details.push({
        ...w,
        x: d.x + ((rim === 1 ? -1 : 1) * (d.width + cap)) / 2,
        width: cap,
        r: d.r * (rim === 1 ? 0.46 : 0.67),
      });
    }
  return {
    discs,
    details,
    axes,
    packs,
    beltWidth: width,
    counts,
    gaps,
    springs,
    damping,
    pitch: opts[9],
    mode,
    depth: depth || 0.068,
    tension,
    dynamic,
    link,
    rim,
    sprung,
    fixed,
    advanced,
    suspension,
  };
}
function wheelPlan(lua, wheels, n, width) {
  const drive = wheels.find((w) => w.role === "drive"),
    idler = wheels.find((w) => w.role === "idler");
  if (!drive || !idler) throw Error("駆動輪と誘導輪が必要です。");
  return axleLayout(wheels, n, originalOptions({ lua }, drive, idler), width);
}

const table = /local N=(\d+)\r?\nlocal wheels=\{(\{[^]*?\})\}\s*(?=local path,total)/;
const row =
  /^\{x=([-\d.e+]+),width=([-\d.e+]+),z=([-\d.e+]+),y=([-\d.e+]+),baseY=([-\d.e+]+),r=([-\d.e+]+),rest=([-\d.e+]+),min=\.12,contact=([-\d.e+]+),scale=([-\d.e+]+),mesh=([02])\}$/;
function parseTrack(bytes) {
  const b = unpackComponent(bytes),
    dec = new TextDecoder("utf-8", { fatal: true });
  const lua = dec.decode(b.assets["track.lua"]),
    m = lua.match(table);
  const lane = lua.match(/matrixBasis\(0,ty,tz,([-\d.e+]+),0,0,0,tz,-ty,([-\d.e+]+),y,z\)/);
  if (!m || !lane) throw Error("転輪表を持つ Workshop 版の履帯を選んでください。");
  const n = +m[1],
    width = +lane[1] * 0.25,
    center = beltCenterX(width);
  const right =
    /^-- TW-side right$/m.test(lua) ||
    b.xml.includes("Right-hand track.") ||
    (/\bRight\b/.test(b.xml.match(/<definition name="([^"]*)"/)?.[1] || "") && Math.abs(center) < 1e-7);
  if (
    !Number.isFinite(width) ||
    width < 0.1 ||
    width > 3 ||
    Math.abs((right ? -center : center) - Number(lane[2])) > 1e-6
  )
    throw Error("履帯の左右方向を確認できません。");
  const lines = m[2].split(/,\s*(?=\{)/);
  const wheels = lines.map((line, i) => {
    const match = line.match(row);
    if (!match) throw Error("未対応の転輪データです。");
    const [x, w, z, y, base, r, rest, _, __, mesh] = match.slice(1).map(Number);
    const role = i < n ? "road" : i < n + 2 ? (mesh === 2 ? "drive" : "idler") : "return";
    if (y !== base) throw Error("転輪の基準高さが不明です。");
    return { role, x: (right ? -x : x) - center, width: w, z, y, r, travel: rest - 0.12 };
  });
  if (lua.includes("-- TW-axles-")) {
    const plan = wheelPlan(lua, wheels, n, width);
    validate(wheels, plan.discs, plan.mode > 0);
  } else validate(wheels);
  if (ordered(wheels).some((w, i) => w !== wheels[i])) throw Error("転輪表の順序が不正です。");
  const metadata = b.assets["workshop-design.json"]
    ? JSON.parse(dec.decode(b.assets["workshop-design.json"]))
    : null;
  const sag =
    metadata?.fields?.sag ?? Number(lua.match(/local depth=math.min\(([\d.e+-]+),\(az-bz\)/)?.[1] || 0);
  if (!Number.isFinite(sag) || sag < 0 || sag > 1) throw Error("たるみ量が不正です。");
  return { bytes, b, lua, wheels, width, right, n, lines, metadata, sag };
}

// Only replace the exact Workshop Drive Hub contact section. User scripts,
// non-Hub components and other physics variants are never converted.
const originalContact = ` -- Same native slip/anchor law in both tangent directions. Implicit contact response
 -- is coupled to ONE shared rotor; the old independent longitudinal traction law is removed.
 local coefficientSum,freeImpulse=0,0
 for _,p in ipairs(points) do
  p.fn=p.fn or p.fy
  p.tangent=p.vy*(-p.nz)+p.z*p.ny
  local sx,sz=p.x,p.tangent-(brake and 0 or rotorRPS*CIRC)
  local norm=math.sqrt(sx*sx+sz*sz)
  if norm>5 then sx=sx*5/norm;sz=sz*5/norm end
  lateralSlip=lateralSlip+math.abs(p.x)/math.max(1,#points)
  longitudinalSlip=longitudinalSlip+math.abs(p.tangent-rotorRPS*CIRC)/math.max(1,#points)
  local a=anchors[p.id];local stiffness=brake and 50/p.r*2000 or 0
  if brake then
   a.x=a.x+sx*dt;a.z=a.z+sz*dt
   local len=math.sqrt(a.x*a.x+a.z*a.z);local bound=p.r*.1
   if len>bound then a.x=a.x*bound/len;a.z=a.z*bound/len end
  end
  local c=50/p.r*100;local m=mass/(3*math.max(N,#points))
  local denominator=1+(c*dt+stiffness*dt*dt)/m
  p.jx=-(c*sx+stiffness*a.x)*dt/denominator
  p.jz=-(c*sz+stiffness*a.z)*dt/denominator
  p.coefficient=c*dt/denominator
  if p.fn<=0 or dt<=0 then p.jx=0;p.jz=0;p.coefficient=0 end
  coefficientSum=coefficientSum+p.coefficient;freeImpulse=freeImpulse+p.jz
 end
 local rotorCorrection=brake and 0 or freeImpulse/(ROTOR_MASS+coefficientSum)
 for _,p in ipairs(points) do
  if dt>0 and p.fn>0 then
   local jx,jz=p.jx,p.jz-p.coefficient*rotorCorrection
   local limit=4*(2*mass)*dt;local mag=math.sqrt(jx*jx+jz*jz)
   if mag>limit then
    jx=jx*limit/mag;jz=jz*limit/mag;anchors[p.id]={x=0,z=0}
    saturatedContacts=saturatedContacts+1
   end
   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).
   local fy=p.fn*p.ny-jz/dt*p.nz
   local fz=p.fn*p.nz+jz/dt*p.ny
   if component.physicsImpulse(jx/dt,fy,fz,offsetX+(p.wx or 0),offsetY+p.y,offsetZ+p.wz,true)==false then
    physicsFailures=physicsFailures+1
   else loadImpulse=loadImpulse+jz;supportForce=supportForce+p.fn*p.ny end
  end
 end
 if brake then rotorRPS=0
 else rotorRPS=(rotorRPS-loadImpulse/(ROTOR_MASS*CIRC))*ROLLING^(dt*60) end
`;
const stockContact = ` -- TW-drive-v1
 -- The small track uses one angular speed and a 0.4 m running radius.
 -- The 8-link sprocket pitch belongs to the renderer only.
 local runningRadius=.4
 local circumference=2*PI*runningRadius
 local slipSum,loaded=0,0
 local step=dt*60
 local forwardGrip,sideGrip=1,1
 for _,p in ipairs(points) do
  p.fn=p.fn or p.fy
  if p.fn>0 then loaded=loaded+1 end
 end
 local pointMass=mass/math.max(loaded,1)
 local totalX,budgetX,absX=0,0,0
 -- Give translation its own allowance. Pure roll gets no extra leverage.
 local slide=ok and finite(vx) and vx or 0
 for _,p in ipairs(points) do
  local a=anchors[p.id]
  if dt<=0 or p.fn<=0 then
   a.x=0;a.z=0
  else
   local sx=p.x
   local tangent=p.z*p.ny-p.vy*p.nz
   local sz=tangent-(brake and 0 or rotorRPS*circumference)
   lateralSlip=lateralSlip+math.abs(sx)/loaded
   longitudinalSlip=longitudinalSlip+math.abs(sz)/loaded
   -- Limit the relative velocity before dropping its normal component.
   local normal=p.vy*p.ny+p.z*p.nz
   local norm=math.sqrt(sx*sx+sz*sz+normal*normal)
   if norm>5 then sx=sx*5/norm;sz=sz*5/norm end
   if brake then
    a.x=a.x+sx*dt;a.z=a.z+sz*dt
    local len=math.sqrt(a.x*a.x+a.z*a.z);local bound=runningRadius*.1
    if len>bound then a.x=a.x*bound/len;a.z=a.z*bound/len end
   end
   local scale=50*dt/runningRadius
   local jx=-scale*(100*sx+2000*a.x)
   local jz=-scale*(100*sz+2000*a.z)
   local limit=4*(2*mass)*dt
   local mag=math.sqrt(jx*jx+jz*jz)
   local slipX,slipZ=math.abs(sx+20*a.x),math.abs(sz+20*a.z)
   if mag>limit then
    jx=jx*limit/mag;jz=jz*limit/mag
    a.x=0;a.z=0;saturatedContacts=saturatedContacts+1
   end
   -- Per-axis budgets limit the response to a common pre-tick velocity.
   local ax,ay=offsetX+(p.wx or 0),offsetY+p.y
   local rollRadius2=math.max(.01,(ax*ax+ay*ay)/4)
   local lateralMass=pointMass/(1+ay*ay/rollRadius2)
   local bx=pointMass*.6*slipX
   local bz=pointMass*.6*slipZ
   p.jx=clamp(jx,-bx,bx)
   p.jz=clamp(jz,-bz,bz)
   p.slip=sz
   totalX=totalX+p.jx;absX=absX+math.abs(p.jx)
   local translation=sx*slide>0 and math.min(math.abs(slide),slipX) or 0
   budgetX=budgetX+lateralMass*.2*slipX+pointMass*.22*translation
  end
 end
 -- Remove excess net side impulse proportionally from the dominant
 -- direction only. Opposing impulses in a pivot keep their full couple.
 -- At elevated grip, keep brake hold within the same net roll budget.
 if brake then budgetX=budgetX/math.max(1,sideGrip) end
 local excess=math.abs(totalX)-budgetX
 local reduction=excess>0 and 2*excess/(absX+math.abs(totalX)) or 0
 for _,p in ipairs(points) do
  if p.jx then
   local jx,jz=p.jx*sideGrip,p.jz*forwardGrip
   if p.jx*totalX>0 then jx=jx*(1-reduction) end
   local ax,ay=offsetX+(p.wx or 0),offsetY+p.y
   local fy=p.fn*p.ny-jz/dt*p.nz
   local fz=p.fn*p.nz+jz/dt*p.ny
   if component.physicsImpulse(jx/dt,fy,fz,ax,ay,offsetZ+p.wz,true)==false then
    physicsFailures=physicsFailures+1
   else
    slipSum=slipSum+p.slip
    loadImpulse=loadImpulse+jz;supportForce=supportForce+p.fn*p.ny
   end
  end
 end
 -- All road and end wheels take part in the mean. Unloaded wheels
 -- contribute their current RPS, return rollers are visual only.
 if brake then rotorRPS=0
 elseif dt>0 then
  local blend=1-(1-.5*forwardGrip)^step
  rotorRPS=(rotorRPS+blend*slipSum/((N+2)*circumference))*ROLLING^step
 end
`;
// Opt-in Small track response. Mode 1 must remain byte-identical so existing
// hubs, including those written on Mac, keep their original behaviour.
const smallTag = " -- TW-grip-small-v1\n";
const smallStart = stockContact.indexOf("   local jx=-scale*");
const smallEnd = stockContact.indexOf(" local excess=");
if (smallStart < 0 || smallEnd <= smallStart) throw Error("stock contact boundaries");
const smallContact =
  stockContact
    .slice(0, smallStart)
    .replace(" -- TW-drive-v1\n", " -- TW-drive-v1\n" + smallTag)
    .replace(/ -- Give translation[^]*?\n for _,p/, " for _,p") +
  `   -- Apply the gains before the shared Small-track force limit.
   -- A sliding patch cannot retain a static brake anchor.
   local ux,uz=sx+20*a.x,sz+20*a.z
   local jx,jz=-scale*100*ux*sideGrip,-scale*100*uz*forwardGrip
   local limit=4*(2*mass)*dt
   local mag=math.sqrt(jx*jx+jz*jz)
   if mag>limit then a.x=0;a.z=0;saturatedContacts=saturatedContacts+1 end
   -- All rays sample the same pre-step velocity. Bound a single step
   -- without rotating the contact vector or changing the normal force.
   local dx,dz=ux*math.min(sideGrip,1),uz*math.min(forwardGrip,1)
   local safe=.9*pointMass*math.sqrt(dx*dx+dz*dz)
   if brake then safe=safe/(1+20*dt) end
   local gain=mag>0 and math.min(1,limit/mag,safe/mag) or 0
   p.jx=jx*gain;p.jz=jz*gain
   p.slip=sz
   totalX=totalX+p.jx;absX=absX+math.abs(p.jx)
   -- Limit only net roll excitation. Preserve opposing forces in a turn.
   local ax,ay=offsetX+(p.wx or 0),offsetY+p.y
   local radius2=math.max(.01,ax*ax+ay*ay)
   budgetX=budgetX+.9*pointMass*math.abs(dx)/(1+ay*ay/radius2)
  end
 end
` +
  stockContact.slice(smallEnd).replace("p.jx*sideGrip,p.jz*forwardGrip", "p.jx,p.jz");
const driveDiag = "f[19]=rotorRPS*CIRC";
const stockDiag = "f[19]=rotorRPS*(2*PI*.4)";
const gripLine = " local forwardGrip,sideGrip=1,1";
// Only new hubs have the numeric input. The old slot zero controls demo speed.
const brakeTag = " -- TW-variable-brake-v1\n";
function hasVariableBrake(lua) {
  return lua.includes(brakeTag);
}
const wheelTag = " -- TW-wheel-brake-v2\n";
function wheelBrake(lua) {
  return lua.includes(wheelTag);
}
// Use the previous tick's braked speed at the patch. A rolling wheel still
// transfers contact momentum to the pipe while the brake is being applied.
function wheelContact(section) {
  return section
    .replace("tangent-(brake and 0 or rotorRPS*circumference)", "tangent-rotorRPS*circumference")
    .replace("a.x=a.x+sx*dt;a.z=a.z+sz*dt", "a.x=a.x+p.x*dt;a.z=a.z+tangent*dt")
    .replace("local bound=runningRadius*.1", "local bound=runningRadius*.1/pedal")
    .replace(
      "   local scale=50*dt/runningRadius",
      "   local holdX,holdZ=a.x*pedal,a.z*pedal\n   local scale=50*dt/runningRadius"
    )
    .replace("if brake then safe=safe/(1+20*dt) end", "if brake then safe=safe/(1+20*dt*pedal) end")
    .replace("2000*a.x", "2000*holdX")
    .replace("2000*a.z", "2000*holdZ")
    .replace("20*a.x", "20*holdX")
    .replace("20*a.z", "20*holdZ")
    .replace(" if brake then rotorRPS=0\n elseif dt>0 then", " if dt>0 then")
    .replace(
      "rotorRPS=(rotorRPS+blend*slipSum/((N+2)*circumference))*ROLLING^step",
      "rotorRPS=rotorRPS+blend*slipSum/((N+2)*circumference)"
    );
}
function driveSection(mode, ride, lua = "") {
  const section = baseDriveSection(mode, ride);
  if (!hasVariableBrake(lua)) return section;
  if (mode > 0 && wheelBrake(lua)) return wheelContact(section);
  // Mix after saturation, so a small pedal input does not lock a fast belt.
  // The virtual rotor only receives the rolling share of the contact response.
  if (mode === 1)
    return section.replace(
      "   p.slip=sz",
      `   if partial then
    local stop=clamp(tangent,-5,5)
    local cap=math.min(limit,pointMass*.6*math.abs(stop)*(1+20*dt))
    local stopping=clamp(-scale*100*stop*(1+20*dt),-cap,cap)
    p.jz=p.jz*(1-pedal)+stopping*pedal
   end
   p.slip=sz`
    );
  return section
    .replace(" local rotorCorrection=", " local rollingLoad=0\n local rotorCorrection=")
    .replace(
      "   local fy=p.fn*p.ny",
      `   local rollingJz=jz
   if partial then
    local c=50/p.r*100
    local m=mass/(3*math.max(N,#points))
    local response=c*dt*(1+20*dt)
    local stopping=clamp(-response*clamp(p.tangent,-5,5)/(1+response/m),-limit,limit)
    jz=jz*(1-pedal)+stopping*pedal*${ride[2] / 100}
   end
   local fy=p.fn*p.ny`
    )
    .replace(
      "else loadImpulse=loadImpulse+jz;",
      "else rollingLoad=rollingLoad+rollingJz;loadImpulse=loadImpulse+jz;"
    )
    .replace("rotorRPS-loadImpulse/", "rotorRPS-rollingLoad/");
}
function baseDriveSection(mode, ride) {
  const [, , front, side] = ride;
  if (mode > 0)
    return (mode === 2 ? smallContact : stockContact).replace(
      gripLine,
      " local forwardGrip,sideGrip=" + front / 100 + "," + side / 100
    );
  const grip =
    (side === 100 ? "" : "   jx=jx*" + side / 100 + "\n") +
    (front === 100 ? "" : "   jz=jz*" + front / 100 + "\n");
  return originalContact.replace("   local fy=p.fn*p.ny", grip + "   local fy=p.fn*p.ny");
}
function hubDriveMode(lua, ride) {
  if (!ride[0] || !lua.includes("-- Track Workshop drive hub v1")) return -1;
  const mode = lua.includes(smallTag) ? 2 : +lua.includes(" -- TW-drive-v1\n");
  if (mode === 2 && (lua.split(smallTag).length !== 2 || (hasVariableBrake(lua) && !wheelBrake(lua))))
    return -1;
  if (wheelBrake(lua) && (!mode || !hasVariableBrake(lua) || !matchesWheelIO(lua))) return -1;
  if (
    lua.split(mode ? stockDiag : driveDiag).length !== 2 ||
    lua.split(driveSection(mode, ride, lua)).length !== 2
  )
    return -1;
  return mode;
}
function setHubDrive(lua, mode, ride) {
  const previous = hubDriveMode(lua, ride);
  const useWheel = mode > 0 && hasVariableBrake(lua);
  if (previous === mode && (mode === -1 || wheelBrake(lua) === useWheel)) return lua;
  if (previous < 0 || ![0, 1, 2].includes(mode)) throw Error("unknown drive");
  const before = driveSection(previous, ride, lua);
  if (useWheel !== wheelBrake(lua)) lua = switchWheelIO(lua, useWheel);
  lua = lua
    .replace(before, driveSection(mode, ride, lua))
    .replace(previous ? stockDiag : driveDiag, mode ? stockDiag : driveDiag);
  if (hubDriveMode(lua, ride) !== mode) throw Error("drive conversion");
  return lua;
}

// Match the complete original sound loop and the three boundaries around
// contact integration. Leave unrelated scripts and custom sound loops alone.
const oldHubLoop = `local soundActive,soundClock=false,0
local SOUND_BASE_RPS=1 -- original recording speed at one shaft revolution/second
local function stopTrackSound()
 if soundActive and component.sfxStop then component.sfxStop(0) end
 soundActive=false;soundClock=0
end
local function updateTrackSound(rps,dt,enabled)
 if not component.sfxPlayLoop or not component.sfxUpdate then return end
 local speed=math.abs(rps)
 if not enabled or speed<0.01 then stopTrackSound();return end
 local pitch=clamp(speed/SOUND_BASE_RPS,0.25,3)
 local volume=0.4*math.sqrt(clamp(speed/SOUND_BASE_RPS,0,1))
 if not soundActive then
  soundActive=component.sfxPlayLoop(0,0,0,0,0,2,60,volume,pitch,2)~=false
  soundClock=0
 else
  soundClock=soundClock+dt
  if soundClock>=0.1 then
   soundClock=soundClock%0.1
   if component.sfxUpdate(0,0,0,0,2,60,volume,pitch)==false then stopTrackSound() end
  end
 end
end`;
function hubLoop(volume) {
  return `local TRACK_MAX_RPS,TRACK_VOLUME=60,${volume}
local soundActive,soundClock,soundAtMax=false,0,false
local function stopTrackSound()
 if soundActive and component.sfxStop then component.sfxStop(0) end
 soundActive=false;soundClock=0;soundAtMax=false
end
local function updateTrackSound(rps,dt,enabled)
 if not component.sfxPlayLoop or not component.sfxUpdate then return end
 local speed=math.min(math.abs(rps),TRACK_MAX_RPS)
 if not enabled or TRACK_VOLUME==0 or speed<0.01 then stopTrackSound();return end
 local atMax=speed>=TRACK_MAX_RPS
 soundClock=soundClock+dt
 if soundActive and soundClock<0.1 and atMax==soundAtMax then return end
 local pitch=speed<1 and math.max(.25,speed) or 1+2*(speed-1)/(TRACK_MAX_RPS-1)
 local volume=.4*(TRACK_VOLUME/100)*math.sqrt(math.min(1,speed))*(.55+.45*speed/TRACK_MAX_RPS)
 soundAtMax=atMax
 if not soundActive then
  soundActive=component.sfxPlayLoop(0,0,0,0,0,2,60,volume,pitch,2)~=false
  soundClock=0
 else
  soundClock=soundClock%0.1
  if component.sfxUpdate(0,0,0,0,2,60,volume,pitch)==false then stopTrackSound() end
 end
end`;
}
const hubSoundParts = [
  [
    "   if enabled then rotorRPS=rpm end",
    "   if enabled then rotorRPS=clamp(rpm,-TRACK_MAX_RPS,TRACK_MAX_RPS) end",
  ],
  [
    " if connected and enabled then\n  local _,rok=component.slotTorqueApplyMomentum",
    ` rotorRPS=clamp(rotorRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS)
 -- Shaft speed drives the belt. The rolling loss is feedback to the pipe.
 local beltRPS=rotorRPS
 if connected and enabled and not brake then beltRPS=clamp(shaftRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS) end
 if connected and enabled then
  local _,rok=component.slotTorqueApplyMomentum`,
  ],
  [
    " or rotorRPS*CIRC\n updateTrackSound(rotorRPS,dt,enabled)",
    " or beltRPS*CIRC\n updateTrackSound(beltRPS,dt,enabled)",
  ],
];
// Use one torque exchange to submit wheel momentum and read resolved RPS.
// Keep the earlier 8-port layout reversible, including a custom pipe multiplier.
const wheelIO = [
  [
    ` local brake=boolean(0) or pedal>=1
 local partial=not brake and pedal>0`,
    wheelTag +
      ` if boolean(0) then pedal=1 end
 local brake=pedal>0`,
  ],
  [
    ` if connected then
  local rpm,rok=component.slotTorqueApplyMomentum(0,0,0)
  if rok and finite(rpm) and math.abs(rpm)<10000 then
   shaftRPS=rpm
   if enabled then rotorRPS=clamp(rpm,-TRACK_MAX_RPS,TRACK_MAX_RPS) end
  else connected=false;rotorRPS=0;torqueFailures=torqueFailures+1 end
 end`,
    ` if connected and not enabled then
  local rpm,rok=component.slotTorqueApplyMomentum(0,0,0)
  if rok and finite(rpm) and math.abs(rpm)<10000 then shaftRPS=rpm
  else connected=false;torqueFailures=torqueFailures+1 end
 end`,
  ],
  [
    ` if partial then rotorRPS=rotorRPS*(1-pedal) end
 rotorRPS=clamp(rotorRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS)
 -- Shaft speed drives the belt. The rolling loss is feedback to the pipe.
 local beltRPS=rotorRPS
 if connected and enabled and not brake then beltRPS=clamp(shaftRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS) end
 if connected and enabled then
  local _,rok=component.slotTorqueApplyMomentum(0,ROTOR_MASS@scale,rotorRPS)
  if not rok then torqueFailures=torqueFailures+1 end
 end`,
    ` -- Resolve the pipe BEFORE applying rolling loss and the brake for the next tick.
 rotorRPS=clamp(rotorRPS,-TRACK_MAX_RPS,TRACK_MAX_RPS)
 if connected and enabled then
  local rpm,rok=component.slotTorqueApplyMomentum(0,ROTOR_MASS@scale,rotorRPS)
  if rok and finite(rpm) and math.abs(rpm)<10000 then
   shaftRPS=rpm
   rotorRPS=clamp(rpm,-TRACK_MAX_RPS,TRACK_MAX_RPS)
  else connected=false;rotorRPS=0;torqueFailures=torqueFailures+1 end
 end
 -- Preserve the 60 RPS sound and animation calibration at the shaft.
 local beltRPS=rotorRPS*(1-pedal)
 rotorRPS=rotorRPS*ROLLING^step*(1-pedal)`,
  ],
  [
    " if partial and connected then beltRPS=beltRPS*(1-pedal) end\n local beltSpeed=beltRPS*CIRC",
    " local beltSpeed=beltRPS*CIRC",
  ],
];
function wheelParts(lua) {
  const scale =
    lua.match(/component\.slotTorqueApplyMomentum\(0,ROTOR_MASS(\*[\d.eE+-]+)?,rotorRPS\)/)?.[1] || "";
  return wheelIO.map((pair) => pair.map((s) => s.replace("@scale", scale)));
}
function matchesWheelIO(lua) {
  return wheelParts(lua).every((pair) => lua.split(pair[1]).length === 2);
}
function switchWheelIO(lua, on) {
  for (const pair of wheelParts(lua)) {
    const from = pair[+!on],
      to = pair[+on];
    if (lua.split(from).length !== 2) throw Error("unsupported brake layout");
    lua = lua.replace(from, to);
  }
  return lua;
}
function hubSoundVolume(lua) {
  if (!lua.includes("-- Track Workshop drive hub v1")) return -1;
  const match = lua.match(/^local TRACK_MAX_RPS,TRACK_VOLUME=60,(\d{1,3})$/m);
  const volume = match ? Number(match[1]) : 100;
  if (
    volume > 100 ||
    (!match && lua.includes("TRACK_MAX_RPS")) ||
    lua.split(match ? hubLoop(volume) : oldHubLoop).length !== 2 ||
    (wheelBrake(lua)
      ? !matchesWheelIO(lua)
      : hubSoundParts.some(
          (p, i) =>
            lua.split(
              i === 2 && hasVariableBrake(lua)
                ? "local beltSpeed=beltRPS*CIRC\n updateTrackSound(beltRPS,dt,enabled)"
                : p[+!!match]
            ).length !== 2
        ))
  )
    return -1;
  return volume;
}
function setHubSound(lua, volume) {
  const before = hubSoundVolume(lua);
  if (before < 0 && volume === -1) return lua;
  if (before < 0 || !Number.isInteger(volume) || volume < 0 || volume > 100) throw Error("track volume");
  const old = !lua.includes("TRACK_MAX_RPS");
  lua = lua.replace(old ? oldHubLoop : hubLoop(before), hubLoop(volume));
  if (old) for (const [from, to] of hubSoundParts) lua = lua.replace(from, to);
  if (hubSoundVolume(lua) !== volume) throw Error("sound conversion");
  return lua;
}

// Keep the stock template reversible. Each added line is scoped to one
// versioned region. Restoring legacy mode recovers the original render loop.
// Keep changes local to the runtime. Strip the exact generated statements
// before recognizing the drive template again, including during round trips.
function tuneSupport(lua, opts, reactions) {
  const [share, , pitch] = opts.slice(axleField.trackShare, axleField.springHeight);
  function before(key, lines) {
    if (lua.split(key).length !== 2) throw Error("unsupported contact template");
    lua = lua.replace(key, () => lines.map((x) => x + " -- TW-support-v1\n").join("") + key);
  }
  if (opts[axleField.holdHeight]) {
    // Force at the design point equals the static reaction. Changing stiffness
    // changes only the slope around that point, including the progressive stop.
    if (!reactions.length || reactions.some((v) => !Number.isFinite(v) || v < 0 || v > 2.000001))
      throw Error("invalid axle reactions");
    before("local N=", ["local twReaction={" + Array.from(reactions).join(",") + "}"]);
    before("      local fy=clamp(k*comp[i]+bump-damping*py,", [
      "      local neutral=twSag[i]",
      "      bump=bump+mass*9.81*twReaction[i]-k*(neutral+4*math.max(0,neutral-.26))",
    ]);
    // A zero-droop axle can carry a preload at the extension stop. Keep
    // the terrain hit test and never apply preload across an air gap.
    if (lua.split("    if ext<REST then\n").length !== 2) throw Error("unsupported ride contact");
    lua = lua.replace("    if ext<REST then\n", "    if ext<=REST+1e-8 then -- TW-hold-contact\n");
    // Paired rockers and explicitly linked groups redistribute normal force.
    // Preserve their total and use the requested static balance at rest.
    if (lua.includes("-- TW-route-v1\n")) {
      lua = lua
        .replace(
          "   p.fn=force*share;q.fn=force-p.fn",
          "   if contact[i] and contact[j] and twReaction[i]+twReaction[j]>0 then share=twReaction[i]/(twReaction[i]+twReaction[j]) end\n   p.fn=force*share;q.fn=force-p.fn"
        )
        .replace(
          "g[1]=g[1]+p.fn;g[2]=g[2]+1;groups[id]=g",
          "g[1]=g[1]+p.fn;g[2]=g[2]+1;g[3]=(g[3] or 0)+twReaction[p.id];groups[id]=g"
        )
        .replace(
          "p.fn=g[1]/g[2];p.fy=p.fn*p.ny",
          "p.fn=g[3]>0 and g[1]*twReaction[p.id]/g[3] or g[1]/g[2];p.fy=p.fn*p.ny"
        );
    }
  }
  if (share) before(" supportMass=mass;", [" mass=mass*" + share / 100]);
  if (pitch) {
    // Transfer only propulsive tangent force to COM height. The sum of
    // longitudinal impulses, lateral grip, slope normal and brake stay intact.
    before("   if component.physicsImpulse(jx/dt,fy,fz,", [
      "   if enabled and not brake and rotorRPS*jz>0 then",
      "    local relief=jz/dt*p.ny*" + pitch / 100,
      "    if component.physicsImpulse(0,0,relief,offsetX+(p.wx or 0),0,offsetZ+p.wz,true)~=false then fz=fz-relief end",
      "   end",
    ]);
  }
  return lua;
}
function stripRoute(lua) {
  lua = lua.replace("    if ext<=REST+1e-8 then -- TW-hold-contact\n", "    if ext<REST then\n");
  lua = lua.replace(/^.* -- TW-support-v1\n/gm, "");
  if (!lua.includes("-- TW-route-v1\n")) return lua;
  const clean = lua
    .replace(/^-- TW-route-v1\n[^]*?^-- TW-route-end\n/m, "")
    .replace(/^.* -- TW-route-step\n/gm, "")
    .replace(" for _,i in ipairs(twFixed) do -- TW-guide-loop", " for i=N+1,N+2 do")
    .replace("w.r+0.02+twExtra+math.min", "w.r+0.02+math.min")
    .replace("w.r+0.02+twExtra+d*", "w.r+0.02+d*")
    .replace(
      "if #twOrder==0 and (guideClock>=.05 or #terrainGuides==0) then",
      "if guideClock>=.05 or #terrainGuides==0 then"
    )
    .replace("top-d+.015+twExtra", "top-d+.015")
    .replace("((twDriven)*circumference)", "((N+2)*circumference)");
  if (clean.includes("TW-route-")) throw Error("invalid route block");
  return clean;
}
function writeRoute(lua, plan, sign, width, sag, fit) {
  const s = plan.suspension;
  if (!plan.advanced && !s.range) return lua;
  const roads = plan.axes.filter((w) => !w.kind);
  const start = roads[0]?.z || 0,
    end = roads.at(-1)?.z || 0;
  const span = plan.axes.map((w) =>
    w.kind ? "false" : end - start > 1e-6 ? (2 * w.z - end - start) / (end - start) : 0
  );
  const control = s.range
    ? "local twRange,twSide,twSpan=" +
      s.range +
      "," +
      -sign +
      ",{" +
      span.join(",") +
      "}\n" +
      rideControl
    : "";
  const step = (t) => t + " -- TW-route-step\n";
  if (s.range) {
    lua = lua.replace(
      "function onAddToSimulation()\n",
      "function onAddToSimulation()\n" + step(" twZeroControl()")
    );
    lua = lua.replace(" elapsed=elapsed+dt\n", " elapsed=elapsed+dt\n" + step(" twControl(dt)"));
    if (!lua.includes(" twControl(dt) -- TW-route-step")) throw Error("control template");
  }
  if (!plan.advanced)
    return lua.replace(
      "function onAddToSimulation()",
      () => "-- TW-route-v1\n" + control + "-- TW-route-end\nfunction onAddToSimulation()"
    );
  const center = beltCenterX(width);
  const order = plan.mode === 2 ? wheelOrder(plan.axes) : [];
  if (!order || (plan.mode === 2 && !order.some((i) => plan.axes[i].role === "drive")))
    throw Error("経路番号を2点以上、重複なく指定してください");
  const extra = ((plan.depth - 0.068) * 0.0683) / 0.068;
  const numList = (data) => "{" + data.join(",") + "}";
  const [roller, , drive] = fit ? fit.map((d) => d[0]) : [[1, 1], null, [1, 1]];
  const scales = [];
  const config = plan.axes.map((w, i) => {
    const pieces = plan.packs[i].slice();
    if (i < plan.details.length) pieces.push(plan.details[i]);
    const dim = w.role === "drive" ? drive : roller;
    scales.push(
      numList(
        pieces.map((d) =>
          numList([
            d.r / (w.role === "drive" ? 0.338 : 0.325) / dim[0],
            d.width / (w.role === "drive" ? 0.21 : 0.19) / dim[1],
          ])
        )
      )
    );
    const parts = pieces.map((d) =>
      numList([
        sign * (center + d.x),
        d.r / (w.role === "drive" ? 0.338 : 0.325),
        d.width / (w.role === "drive" ? 0.21 : 0.19),
      ])
    );
    return (
      "{wheelCount=" +
      plan.packs[i].length +
      ",design=" +
      w.y +
      ",kind=" +
      w.kind +
      ",group=" +
      (w.kind ? 0 : w.group) +
      ",slope=" +
      Math.tan((w.angle * Math.PI) / 180) +
      ",r=" +
      w.r +
      ",parts=" +
      numList(parts) +
      "}"
    );
  });
  const plates = plateFrames(plan, width, center, 0, 0, 0, 1).map((m) =>
    numList([m[2], m[4], m[9], sign * m[12], -m[13]])
  );
  const turns = order.map((i, k) => {
    if (order.length < 3) return 1;
    const a = plan.axes[order[(k + order.length - 1) % order.length]],
      b = plan.axes[i],
      c = plan.axes[order[(k + 1) % order.length]];
    return (b.z - a.z) * (c.y - b.y) - (b.y - a.y) * (c.z - b.z) < -1e-7 ? -1 : 1;
  });
  const defs = [
    "-- TW-route-v1",
    control,
    "local twId,twStroke,twRate=" +
      [1 + plan.axes.findIndex((w) => w.role === "idler"), s.takeUp, s.rate * 1000].join(","),
    "local twReach=" + s.range,
    "local twMode,twShow,twArm,twDir,twMax,twHold,twLane=" +
      [s.motion, !!s.arms, s.radius, s.sign, (s.limit * Math.PI) / 180, !!s.hold, sign * armLane].join(
        ","
      ),
    "local twRadial,twWidth=" + roller[0] + "," + roller[1],
    "local twScales=" + numList(scales),
    "local twTurns=" + numList(turns),
    "local twAxes=" + numList(config),
    "local twOrder=" + numList(order.map((i) => i + 1)),
    "local twPlates=" + numList(plates),
    "local twExtra,twSlack,twMotion,twDriven=" +
      [
        extra,
        sag * (1 - plan.tension / 100),
        (plan.dynamic / 100) * (1 - plan.tension / 100),
        plan.sprung + plan.fixed,
      ].join(","),
    (fit
      ? routeRuntime.replace("0,ty*d[1],tz*d[1],d[2],0,0,0,tz*d[3],-ty*d[3],", "0,ty,tz,1,0,0,0,tz,-ty,")
      : routeRuntime
    ).trimEnd(),
    "-- TW-route-end",
    "",
  ].join("\n");
  function sub(pattern, replacement) {
    if (lua.split(pattern).length !== 2) throw Error("非対応の履帯テンプレート " + pattern.slice(0, 40));
    lua = lua.replace(pattern, () => replacement);
  }

  const before = (a, b) => sub(a, step(b) + a);
  const after = (a, b) => sub(a + "\n", a + "\n" + step(b));
  sub("function onAddToSimulation()", defs + "function onAddToSimulation()");
  after(
    s.range ? " twZeroControl() -- TW-route-step" : "function onAddToSimulation()",
    " twReset();twDepth=twSlack;twFilter=twSlack;rebuild=twRebuild"
  );
  before(" local speed,vok=0,false", " k=k*N/math.max(1,#twRoad);damping=damping*N/math.max(1,#twRoad)");
  after(" for i=1,N do local w=wheels[i];rayX=w.x", "  if twAxes[i].kind==0 then");
  before(" -- Fixed end wheels:", " end");
  sub(" for i=N+1,N+2 do\n", " for _,i in ipairs(twFixed) do -- TW-guide-loop\n");
  before(" -- Sweep the road wheels", " twBalance(points)");
  after("   local CONTACT_R=w.contact", "   if twAxes[i].kind==0 then");
  before(" for i=1,N+2 do\n", " end");
  before(" -- Sweep the road wheels", " twKinematics(points,comp,contact)");
  if (s.hold) {
    before("local function outputs(", "local twForce,twTaut=0,false");
    before(" component.setOutputLogicSlotComposite(0,", " f[32]=twForce;b[13]=twTaut");
    sub("\n rebuild()\n", "\n rebuild()\n" + step(" twForce=twTension;twTaut=twError>.001"));
  }

  sub("\n rebuild()\n", "\n" + step(" twUpdate(dt)") + " rebuild()\n");
  before(
    " if #path==0 then rebuild() end",
    " if twAxes then if #path==0 then twRebuild() end;twDraw();return end"
  );
  lua = lua
    .replace("w.r+0.02+math.min", "w.r+0.02+twExtra+math.min")
    .replace("w.r+0.02+d*", "w.r+0.02+twExtra+d*");
  lua = lua.replace(
    "if guideClock>=.05 or #terrainGuides==0 then",
    "if #twOrder==0 and (guideClock>=.05 or #terrainGuides==0) then"
  );
  lua = lua.replace("top-d+.015", "top-d+.015+twExtra");
  lua = lua.replace("((N+2)*circumference)", "((twDriven)*circumference)");
  return lua;
}

// Preserve the original design constants used for rotation, contact and
// reopening the BIN. Only the draw transforms consume the fitted dimensions.
function writeFit(lua, fit, plan) {
  const [roller, , drive] = fit.map((d) => d[0]);
  const step = (line) => "  " + line + " -- TW-fit-step\n";
  const insert = (needle, line) => {
    const at = lua.lastIndexOf(needle);
    if (at < 0) throw Error("missing mesh draw");
    lua = lua.slice(0, at) + step(line) + lua.slice(at);
  };
  if (!plan.advanced) {
    insert(
      "  if w.mesh==2 then ok=component.renderMesh2(m)else ok=component.renderMesh0(m)end",
      "local fitR,fitW=" +
        roller[0] +
        "," +
        roller[1] +
        ";if w.mesh==2 then fitR,fitW=" +
        drive[0] +
        "," +
        drive[1] +
        " end;m[2]=m[2]/fitR;m[3]=m[3]/fitR;m[5]=m[5]/fitW;m[10]=m[10]/fitR;m[11]=m[11]/fitR"
    );
    insert("  if component.renderMesh1(m)==false", "m[2]=ty;m[3]=tz;m[5]=1");
  }
  return "-- TW-fit-v1 " + JSON.stringify(fit) + "\n" + lua;
}

// Draft headers include the optional upper row. Wheel records use z/y/radius/width/travel/lane
// for each road wheel. Keep XML and slots identical. Only known calibration expressions are editable.
const driveLane = /matrixBasis\(0,ty,tz,[-\d.e+]+,0,0,0,tz,-ty,[-\d.e+]+,y,z\)/;
function setSag(lua, sag) {
  const prev =
    /^   if n\.y>0 and bz<az then\n    local depth=math\.min\([^\n]*\n[^]*?^   else line\(az,ay,bz,by\) end$/m;
  if (prev.test(lua)) return lua.replace(prev, () => sagLua(sag));
  if (!sag) return lua;
  const run = "\n   line(az,ay,bz,by)\n";
  if (lua.split(run).length !== 2) throw Error("unsupported sag");
  return lua.replace(run, () => "\n" + sagLua(sag) + "\n");
}
// Older BINs need no metadata. Keep disabled rollers in a data-only Lua
// comment, outside the physics table, so removing the upper row is reversible.
const storedRow = /^-- TW-return-v1 (\[[^\r\n]*\])\r?$/m;
const asValues = (w) => [w.z, w.y, w.r, w.width, w.travel, w.x];
function fromValues(values, role) {
  const [z, y, r, width, travel, x] = values;
  return { role, z, y, r, width, travel, x };
}
function returnData(src) {
  const active = src.wheels.slice(src.n + 2);
  if (active.length) return active;
  const m = src.lua.match(storedRow);
  if (!m || m[1].length > 12288) return [];
  try {
    const rows = JSON.parse(m[1]);
    if (!Array.isArray(rows) || rows.length > 28) return [];
    const saved = rows.map((a) => fromValues(a, "return"));
    if (
      saved.some(
        (w) =>
          !asValues(w).every(Number.isFinite) ||
          w.r < 0.08 ||
          w.r > 2 ||
          w.width < 0.05 ||
          w.width > 2 ||
          Math.abs(w.x) > 2 ||
          Math.abs(w.z) > 15 ||
          Math.abs(w.y) > 5 ||
          w.travel < 0 ||
          w.travel > 1.5
      )
    )
      return [];
    return saved;
  } catch {
    return [];
  }
}
// Match complete, known expressions only. Restore the exact baseline at 100%.
// The grip factors stretch the axes of the original capped friction circle.
// Scaling before conversion to world forces leaves the normal load untouched.
const rideLimits = [
  [10, 500],
  [0, 500],
  [0, 150],
  [0, 150],
];
const rideDefaults = [100, 100, 100, 100];
const rideK = "local k=mass*9.81/(N*0.15)";
const rideD = "local damping=1.6*math.sqrt(k*mass/N)";
const rideContact = "   local fy=p.fn*p.ny-jz/dt*p.nz";
const rideTag = /^ -- TW-ride-v1 (\d{1,3}) (\d{1,3}) (\d{1,3}) (\d{1,3})$/m;
function validRide(v) {
  return (
    v.length === 4 &&
    v.every((x, i) => Number.isInteger(x) && x >= rideLimits[i][0] && x <= rideLimits[i][1])
  );
}
function rideLines(v) {
  const [spring, damping, forward, side] = v;
  const scaled = (expr, p) => (p === 100 ? expr : expr + "*" + p / 100);
  const tag = v.every((x) => x === 100) ? "" : "-- TW-ride-v1 " + v.join(" ") + "\n ";
  const grip =
    (side === 100 ? "" : "   " + scaled("jx=jx", side) + "\n") +
    (forward === 100 ? "" : "   " + scaled("jz=jz", forward) + "\n");
  return [tag + scaled(rideK, spring) + "\n " + scaled(rideD, damping), grip + rideContact];
}
function readRide(lua) {
  const m = lua.match(rideTag);
  const v = m ? m.slice(1).map(Number) : rideDefaults;
  const unsupported = [0, 0, 0, 0];
  if (!validRide(v) || (!m && lua.includes("TW-ride-")) || lua.split("TW-ride-").length > (m ? 2 : 1))
    return unsupported;
  const [vertical, contact] = rideLines(v);
  if (lua.includes(" -- TW-drive-v1\n") || hasVariableBrake(lua)) {
    return hubDriveMode(lua, v) >= 0 && lua.split(" " + vertical + "\n").length === 2 ? v : unsupported;
  }
  for (const part of [
    " " + vertical + "\n",
    "   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).\n" + contact + "\n",
    "   local jx,jz=p.jx,p.jz-p.coefficient*rotorCorrection\n",
  ]) {
    if (lua.split(part).length !== 2) return unsupported;
  }
  return v;
}
function writeRide(lua, v) {
  const before = readRide(lua);
  if (before.every((x, i) => x === v[i])) return lua;
  if (!before[0] || !validRide(v)) throw Error("unsupported ride");
  const [k, g] = rideLines(before),
    [k2, g2] = rideLines(v);
  lua = lua.replace(" " + k + "\n", " " + k2 + "\n");
  const mode = hubDriveMode(lua, before);
  if (mode >= 0) lua = lua.replace(driveSection(mode, before, lua), driveSection(mode, v, lua));
  else
    lua = lua.replace(
      "   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).\n" + g + "\n",
      "   -- Tangent is (0,-nz,ny); normal is (0,ny,nz).\n" + g2 + "\n"
    );
  if (!readRide(lua).every((x, i) => x === v[i])) throw Error("ride mismatch");
  return lua;
}
// Keep the editable wheel table and the preview in design coordinates.
// Shift the spring origin once when Lua loads, before any contact queries.
const heightStart = "local path,total,phase,spin,elapsed={},1,0,0,0\n";
const heightDemo = "w.y=w.baseY+0.18+0.14*math.sin(elapsed*2+(i-1)*1.6)";
const loadedDemo = "w.y=w.baseY+(w.rest-w.min)*(.5+.5*math.sin(elapsed*2+(i-1)*1.6))";
const heightLoop = "for i=1,N do local w=wheels[i]; w.baseY=w.baseY-twSag[i]; w.y=w.baseY end";
const heightBlock = /^-- TW-height-v1 ([0-9.e+-]+)\nlocal twSag=\{([0-9.e+,\-]+)\}\n[^\n]+\n/m;
function heightInfo(src, enabled, pending) {
  const lua = src.lua,
    m = lua.match(heightBlock);
  if (m || lua.includes("TW-height-") || lua.includes("twSag")) {
    if (
      !m ||
      !enabled ||
      !lua.includes(heightStart + m[0]) ||
      !m[0].endsWith(heightLoop + "\n") ||
      lua.split("TW-height-").length !== 2 ||
      lua.split("twSag").length !== 3 ||
      (!hasVariableBrake(lua) && !lua.includes(loadedDemo))
    )
      throw Error("height version");
    const span = Number(m[1]),
      distances = m[2].split(",").map(Number);
    if (
      !Number.isFinite(span) ||
      span < 0 ||
      span > 1024 ||
      distances.length !== src.n ||
      distances.some((d, i) => !Number.isFinite(d) || d < 0 || d > src.wheels[i].travel + 1e-7)
    )
      throw Error("height data");
    return [1, span];
  }
  if (
    !enabled ||
    [
      heightStart,
      hasVariableBrake(lua) ? "  do -- road contact" : heightDemo,
      "local anchor=w.baseY+REST",
      "local bump=4*k*math.max(0,comp[i]-0.26)",
      "w.y=anchor-clamp(ext,MIN_EXT,REST)",
    ].some((line) => lua.split(line).length !== 2)
  )
    return [-1, 0];
  return [+pending, 0];
}
function writeHeight(lua, mode, span, drop, roads) {
  if (lua.includes("TW-height-")) lua = lua.replace(heightBlock, "").replace(loadedDemo, heightDemo);
  if (mode !== 1) return lua;
  if (
    !drop ||
    drop.length !== roads.length ||
    drop.some((d, i) => !Number.isFinite(d) || d < 0 || d > Math.max(0, roads[i].travel - 0.02) + 1e-7)
  )
    throw Error("height bounds");
  const block =
    "-- TW-height-v1 " +
    span +
    "\nlocal twSag={" +
    Array.from(drop).join(",") +
    "}\n" +
    heightLoop +
    "\n";
  return lua.replace(heightStart, heightStart + block).replace(heightDemo, loadedDemo);
}
// Preserve exact literals on unrelated edits, including custom retention and load scales.
const hubRollingLine = /^local ROLLING=([\d.eE+-]+)(?=[ \t]*(?:--|$))/m;
const hubMassLine = /^local ROTOR_MASS=([\d.eE+-]+)(?=[ \t]*(?:--|$))/m;
const hubPipeCall = /component\.slotTorqueApplyMomentum\(0,ROTOR_MASS(?:\*([\d.eE+-]+))?,rotorRPS\)/;
function validDrivetrain([rolling, count, scale]) {
  return (
    Number.isFinite(rolling) &&
    rolling >= 0.9 &&
    rolling <= 1 &&
    Number.isFinite(count) &&
    count >= 0 &&
    count <= 100 &&
    Number.isFinite(scale) &&
    scale >= 0 &&
    scale <= 5
  );
}
function drivetrain(lua, mode) {
  const unsupported = [-1, -1, -1];
  if (
    mode < 0 ||
    lua.split("local ROLLING=").length !== 2 ||
    lua.split("local ROTOR_MASS=").length !== 2 ||
    lua.split("component.slotTorqueApplyMomentum(0,ROTOR_MASS").length !== 2
  )
    return unsupported;
  const call = lua.match(hubPipeCall);
  if (!call) return unsupported;
  const result = [
    Number(lua.match(hubRollingLine)?.[1]),
    (Number(lua.match(hubMassLine)?.[1]) - 40) / 10.5,
    Number(call[1] ?? 1),
  ];
  return validDrivetrain(result) ? result : unsupported;
}
function writeDrivetrain(lua, mode, values) {
  const old = drivetrain(lua, mode);
  if (old.every((x, i) => x === values[i])) return lua;
  if (old[0] < 0 || !validDrivetrain(values)) throw Error("unsupported drivetrain");
  const [rolling, roads, scale] = values;
  // Drive and idler each contribute 20. Only road wheels add suspended mass.
  if (Math.abs(roads - old[1]) > 1e-8)
    lua = lua.replace(hubMassLine, "local ROTOR_MASS=" + Math.round(80 + 21 * roads) / 2);
  if (rolling !== old[0]) lua = lua.replace(hubRollingLine, "local ROLLING=" + rolling);
  if (scale !== old[2])
    lua = lua.replace(
      hubPipeCall,
      "component.slotTorqueApplyMomentum(0,ROTOR_MASS" + (scale === 1 ? "" : "*" + scale) + ",rotorRPS)"
    );
  return lua;
}
function writeAxles(lua, opts, plan, ride) {
  const fields = [];
  for (let i = 3; i < opts.length; i++)
    if (i !== axleField.hasSuspensionPort && (i === 3 || i >= 7) && opts[i] !== (i === 9 ? 0.28 : 0))
      fields.push([i, opts[i]]);
  lua = lua.replace(axleTag, "");
  if (fields.length) lua = "-- TW-axles-v1 " + JSON.stringify(fields) + "\n" + lua;
  const { counts, gaps, springs, damping, pitch } = plan;
  function exchange(old, next) {
    if (lua.split(old).length !== 2) throw Error("unsupported track template");
    lua = lua.replace(old, () => next);
  }
  const render = /^  -- TW-discs-begin\n[^]*?^  -- TW-discs-end\n/m;
  const wheel =
    /^  local m=matrixBasis\(0,-s\*scale,c\*scale,w.width\/[^\n]*\n  local ok\n  if w.mesh==2 then [^\n]*\n  if ok==false then [^\n]*\n/m;
  if (render.test(lua)) {
    const original = lua
      .match(render)[0]
      .replace(/^  m\[13\]=w.x\+\(disc-.*\n/m, "")
      .match(wheel);
    if (!original) throw Error("disc block");
    lua = lua
      .replace(render, original[0])
      .replace(/^local twCopies=.*\n/m, "")
      .replace("for twIndex,w in ipairs(wheels) do", "for _,w in ipairs(wheels) do");
  }
  if (counts.some((n) => n > 1)) {
    const original = lua.match(wheel);
    if (!original) throw Error("wheel render");
    const loop = " for _,w in ipairs(wheels) do\n  local angle=spin";
    exchange(loop, " for twIndex,w in ipairs(wheels) do\n  local angle=spin");
    exchange(
      "function onRender()",
      "local twCopies={" +
        counts.join(",") +
        "};local twGaps={" +
        gaps.join(",") +
        "}\nfunction onRender()"
    );
    exchange(
      original[0],
      `  -- TW-discs-begin
  local copies=twCopies[twIndex]
  for disc=1,copies do
${original[0].replace("  local ok\n", "  m[13]=w.x+(disc-(copies+1)/2)*(w.width+twGaps[twIndex])\n  local ok\n")}  end
  -- TW-discs-end
`
    );
  }
  lua = lua.replace(/^local twSpring=.*\n/m, "").replace(/^      local k=k\*twSpring\[i\].*\n/m, "");
  if (springs.some(Boolean) || damping.some(Boolean)) {
    if (!ride[0]) throw Error("independent springs unavailable");
    const k = springs.map((v) => (v || ride[0]) / ride[0]);
    const d = damping.map((v) => (v === -1 ? 0 : (v || ride[1]) / 100));
    const bump = "      local bump=4*k*math.max(0,comp[i]-0.26)";
    exchange(
      bump,
      "      local k=k*twSpring[i];local damping=1.6*math.sqrt(k*mass/N)*twDamp[i]\n" + bump
    );
    lua = "local twSpring={" + k.join(",") + "};local twDamp={" + d.join(",") + "}\n" + lua;
  }
  if (pitch !== 0.28 || lua.includes("-- TW-pitch")) {
    lua = lua.replace(/^  m\[2\]=ty\*PITCH.*-- TW-pitch\n/m, "");
    if (!/^local PITCH=[\d.e+-]+$/m.test(lua)) throw Error("pitch");
    lua = lua.replace(/^local PITCH=[\d.e+-]+$/m, "local PITCH=" + pitch);
    lua = lua.replace("spin=(-phase*PITCH/.28*2*PI/8)", "spin=(-phase*2*PI/8)");
    if (pitch !== 0.28) lua = lua.replace("spin=(-phase*2*PI/8)", "spin=(-phase*PITCH/.28*2*PI/8)");
    if (pitch !== 0.28)
      exchange(
        "  if component.renderMesh1(m)==false",
        "  m[2]=ty*PITCH/.28;m[3]=tz*PITCH/.28 -- TW-pitch\n  if component.renderMesh1(m)==false"
      );
  }
  return lua;
}

function bakeLayout(src, wheels, n, width, sag, enabled, rollers, settings, drop, opts, plan) {
  const right = !!settings[4],
    sign = right ? -1 : 1,
    center = beltCenterX(width);
  const lines = wheels.map((w, i) => {
    const j = i < n ? i : i - n + src.n,
      original = src.wheels[j];
    if (
      right === src.right &&
      original &&
      original.role === w.role &&
      (i >= n || i < src.n) &&
      width === src.width &&
      ["r", "width", "x", "travel"].every((k) => w[k] === original[k])
    ) {
      if (w.y === original.y && w.z === original.z) return src.lines[j];
      return src.lines[j].replace(
        /,z=[^,]+,y=[^,]+,baseY=[^,]+/,
        ",z=" + w.z + ",y=" + w.y + ",baseY=" + w.y
      );
    }
    const drive = w.role === "drive";
    return `{x=${sign * (center + w.x)},width=${w.width},z=${w.z},y=${w.y},baseY=${w.y},r=${w.r},rest=${w.travel + 0.12},min=.12,contact=${w.r + 0.015},scale=${w.r / (drive ? 0.338 : 0.325)},mesh=${drive ? 2 : 0}}`;
  });
  let lua = src.lua.replace(table, (_, old, body) =>
    _.replace("local N=" + old, "local N=" + n).replace(body, lines.join(",\n"))
  );
  if (!enabled && rollers.length) {
    const comment = "-- TW-return-v1 " + JSON.stringify(rollers.map(asValues));
    if (storedRow.test(lua)) lua = lua.replace(storedRow, comment);
    else lua = lua.replace(table, (m) => comment + "\n" + m);
  } else if (storedRow.test(lua)) lua = lua.replace(/^-- TW-return-v1 \[[^\r\n]*\]\r?\n/m, "");
  const [ox, oy, oz, mass, hub, auto] = settings.slice(5);
  if (mass > 0) {
    if (
      ![ox, oy, oz].every((v) => Number.isFinite(v) && Math.abs(v) <= 100) ||
      !(mass >= 30 && mass <= 100000)
    )
      throw Error("calibration");
    const [x, y, z, m] = calibration(src.lua, hub);
    const key = "offsetX=" + ox + ";offsetY=" + oy + ";offsetZ=" + oz + " -- generated";
    if (!m) throw Error("unsupported calibration");
    if (ox !== x || oy !== y || oz !== z) lua = lua.replace(calibrationPattern, key);
    if (mass !== m)
      lua = lua.replace(
        hub ? hubMass : legacyMass,
        hub ? "then mass=" + mass + " end;mass=clamp" : "local mass=" + mass + ";mass=clamp"
      );
    lua = lua.replace(/^-- TW-COM manual\n/m, "");
    if (!auto) lua = "-- TW-COM manual\n" + lua;
    if (calibration(lua, hub).some((v, i) => v !== settings[i + 5])) throw Error("calibration mismatch");
  }
  if (hub) {
    lua = lua
      .replace("local hubPending=true", "local hubPending=false")
      .replace(/^-- TW-side right\n/m, "");
    if (right) lua = "-- TW-side right\n" + lua;
    if (!lua.includes("local hubPending=false")) throw Error("hub layout");
  }
  if (width !== src.width || right !== src.right)
    lua = lua.replace(
      driveLane,
      `matrixBasis(0,ty,tz,${width / 0.25},0,0,0,tz,-ty,${sign * center},y,z)`
    );
  if (sag !== src.sag || sag > 0) lua = setSag(lua, sag);
  lua = writeRide(lua, settings.slice(11, 15));
  if (hub) lua = setHubDrive(lua, settings[17], settings.slice(11, 15));
  if (hub) lua = setHubSound(lua, settings[18]);
  const train = settings.slice(19, 22);
  if (hub) lua = writeDrivetrain(lua, settings[17], train);
  if (opts[axleField.holdHeight] && (!hub || settings[15] !== 1 || drop.length !== 2 * n))
    throw Error("missing axle reactions");
  lua = writeHeight(
    lua,
    settings[15],
    settings[16],
    opts[axleField.holdHeight] ? drop.slice(0, n) : drop,
    wheels.slice(0, n)
  );
  lua = writeAxles(lua, opts, plan, settings.slice(11, 15));
  const assets = { ...sourceMeshes(src.b.assets, src.fit) };
  if (hub)
    assets["track_frame.mesh"] = driveHubFrame(
      twMountTemplate,
      width,
      plan.discs,
      assets["track_frame.mesh"]
    );
  const preview = previewMesh(wheels, width, assets, sag, plan.discs, plan.pitch, plan, hub);
  assets["editor_preview.mesh"] = right && !hub ? mirrorMeshX(preview) : preview;
  const fit = hub ? fitTrackMeshes(assets, plan) : null;
  lua = writeRoute(lua, plan, sign, width, sag, fit);
  if (hub) lua = tuneSupport(lua, opts, opts[axleField.holdHeight] ? drop.slice(n) : []);
  if (fit) lua = writeFit(lua, fit, plan);
  assets["track.lua"] = utf8.encode(lua);
  if (src.metadata) {
    const m = structuredClone(src.metadata),
      orig = ordered(m.wheels);
    if (
      orig.length !== src.wheels.length ||
      orig.some(
        (w, i) => w.role !== src.wheels[i].role || w.z !== src.wheels[i].z || w.y !== src.wheels[i].y
      )
    )
      throw Error("design mismatch");
    m.wheels = wheels.map((w, i) => ({ ...orig[i < n ? Math.min(i, src.n - 1) : i - n + src.n], ...w }));
    if (mass > 0) {
      m.fields.mass = mass;
      (right ? ["rcx", "rcy", "rcz"] : ["cx", "cy", "cz"]).forEach(
        (key, i) => (m.fields[key] = -settings[i + 5])
      );
    }
    if (settings[11] && (!settings.slice(11, 15).every((x) => x === 100) || m.fields.ridePercent)) {
      const [spring, damping, forward, side] = settings.slice(11, 15);
      m.fields.ridePercent = { spring, damping, forward, side };
    }
    if (settings[15] === 1)
      m.fields.rideHeight = { mode: "static", span: settings[16], sag: Array.from(drop) };
    else if (settings[15] === 0) delete m.fields.rideHeight;
    if (hub && train[0] >= 0) {
      const old = drivetrain(src.lua, settings[17]);
      m.fields.fixedLoad = false;
      m.fields.loadWheelCount = 0; // Workshop auto-count
      if (train[0] !== old[0]) m.fields.rolling = train[0];
      if (train[2] !== old[2]) m.fields.driveLoadScale = train[2];
    }
    m.fields.beltWidth = width;
    m.fields.sag = sag;
    assets["workshop-design.json"] = utf8.encode(JSON.stringify(m));
  }
  // Migrate only a recognized stock mount when recompiling. Retain all
  // original nodes, attachment face, voxel and buoyancy data verbatim.
  let xml = src.b.xml;
  const upgrade = hub && twHubUpgrades.find(([before]) => before === xml);
  if (upgrade) {
    const fitted = driveHubFrame(twMountTemplate, width, plan.discs);
    if (
      fitted.length === assets["track_frame.mesh"].length &&
      fitted.every((v, i) => v === assets["track_frame.mesh"][i])
    )
      xml = upgrade[1];
  }
  const output = packComponent(xml, assets),
    check = parseTrack(output);
  check.lua = stripRoute(check.lua);
  if (hub && drivetrain(check.lua, settings[17]).some((v, i) => Math.abs(v - train[i]) > 1e-8))
    throw Error("drivetrain round trip");
  if (hub && hubSoundVolume(check.lua) !== settings[18]) throw Error("sound round trip");
  if (hub && hubDriveMode(check.lua, readRide(check.lua)) !== settings[17])
    throw Error("drive round trip");
  if (heightInfo(check, !!(readRide(check.lua)[0] && mass), false)[0] !== settings[15])
    throw Error("height round trip");
  // All six dimensions must round-trip for every wheel.
  function sameWheel(w, i) {
    const original = wheels[i];
    const near = (a, b) => Math.abs(a - b) <= 1e-9;
    return (
      w.role === original.role &&
      near(w.z, original.z) &&
      near(w.y, original.y) &&
      near(w.r, original.r) &&
      near(w.width, original.width) &&
      near(w.travel, original.travel) &&
      near(w.x, original.x)
    );
  }
  if (
    check.b.xml !== xml ||
    check.n !== n ||
    check.width !== width ||
    check.sag !== sag ||
    check.right !== right ||
    check.wheels.length !== wheels.length ||
    !check.wheels.every(sameWheel)
  )
    throw Error("round trip");
  const roundTrip = originalOptions(
    check,
    check.wheels.find((w) => w.role === "drive"),
    check.wheels.find((w) => w.role === "idler")
  );
  if (roundTrip.some((v, i) => Math.abs(opts[i] - v) > 1e-9)) throw Error("axle round trip");
  return output;
}
const calibrationPattern = /offsetX=([-+.0-9e]+);offsetY=([-+.0-9e]+);offsetZ=([-+.0-9e]+) -- generated/;
const hubMass = /then mass=([-+.0-9e]+) end;mass=clamp/;
const legacyMass = /local mass=([-+.0-9e]+);mass=clamp/;
function calibration(lua, hub) {
  const offset = lua.match(calibrationPattern),
    mass = lua.match(hub ? hubMass : legacyMass);
  if (!offset || !mass) return [0, 0, 0, 0];
  const values = [...offset.slice(1), mass[1]].map(Number);
  if (
    !values.every(Number.isFinite) ||
    values[3] < 30 ||
    values[3] > 100000 ||
    values.slice(0, 3).some((v) => Math.abs(v) > 100)
  )
    return [0, 0, 0, 0];
  return values;
}
// Version the generated component, independently of the loader or panel.
// A missing stamp only identifies a legacy block after template validation.
const blockVersion = "1.1.5";
const blockTag = /^-- TW-block-version (\d+\.\d+\.\d+)\n/m;
const blockSchemas = new Set(twHubUpgrades.flat());
// Pre-actuator hubs retain their original eight-node definition. Never
// append a port or change a voxel on an existing workbench placement.
blockSchemas.add(
  twHubUpgrades[0][0]
    .replace(" Number 32 tension estimate (N), bool 13 insufficient take-up.", "")
    .replace(
      /^    <logic_node [^\n]*label="Suspension Control"[^\n]*\n[^\n]*\n    <\/logic_node>\n/m,
      ""
    )
    .replace('    <voxel flags="2">\n      <position x="0" y="1" z="-1" />\n    </voxel>\n', "")
);
function blockState(src, pending, driveMode, train, height, cal) {
  const lua = src.lua,
    tag = lua.match(blockTag);
  if (lua.includes("TW-block-")) {
    if (!tag || lua.split("TW-block-").length !== 2) return 4;
    const v = tag[1].split(".").map(Number),
      latest = blockVersion.split(".").map(Number);
    if (!v.every(Number.isSafeInteger) || v.join(".") !== tag[1]) return 4;
    const i = v.findIndex((n, k) => n !== latest[k]);
    if (i < 0) return 8;
    if (v[i] > latest[i]) return 4;
  }
  if (
    !blockSchemas.has(src.b.xml) ||
    driveMode < 0 ||
    train[0] < 0 ||
    !cal[3] ||
    height[0] < 0 ||
    !hasVariableBrake(lua) ||
    lua.split("-- Track Workshop drive hub v1\n").length !== 2 ||
    lua.split("local hubPending=").length !== 2 ||
    !lua.includes("local hubPending=" + pending + "\n") ||
    (lua.match(/\bTW-[\w-]+-v\d+\b/g) || []).some(
      (t) =>
        !/^TW-(?:drive|fit|height|axles|ride|route|support|return|variable-brake|grip-small)-v1$/.test(
          t
        ) && t !== "TW-wheel-brake-v2"
    )
  )
    return tag ? 4 : 0;
  return 2;
}
function trackGeometry(bytes, edits, bake, drop, native = false) {
  const src = parseTrack(bytes);
  src.fit = trackFit(src.lua);
  src.lua = stripRoute(src.lua.replace(fitTag, "").replace(/^.* -- TW-fit-step\n/gm, ""));
  if (
    ![
      'mesh_0_name="stock_roller.mesh"',
      'mesh_1_name="stock_link.mesh"',
      'mesh_2_name="stock_drive.mesh"',
      'lua_filename="track.lua"',
      'type="66"',
    ].every((tag) => src.b.xml.includes(tag))
  )
    throw Error("definition");
  const assets = src.b.assets;
  if (assets["track_frame.mesh"].length === assets["editor_preview.mesh"].length)
    throw Error("alignment copy");
  const hub = src.lua.includes("-- Track Workshop drive hub v1");
  const pending = hub && src.lua.includes("local hubPending=true");
  const drive = src.wheels.find((w) => w.role === "drive"),
    idler = src.wheels.find((w) => w.role === "idler");
  const cal = calibration(src.lua, hub);
  const ride = readRide(src.lua);
  const height = heightInfo(src, !!(ride[0] && cal[3]), pending);
  const driveMode = hubDriveMode(src.lua, ride);
  const volume = hub ? hubSoundVolume(src.lua) : -1;
  const train = drivetrain(src.lua, driveMode);
  // Header bits for the native editor only: pending=1, legacy=2, protected=4, current=8.
  const revision = hub ? blockState(src, pending, driveMode, train, height, cal) : 0;
  if (bake && revision === 4) throw Error("unsupported block version");
  if (bake && revision === 2)
    src.lua = "-- TW-block-version " + blockVersion + "\n" + src.lua.replace(blockTag, "");
  const settings = edits.length
    ? Array.from(edits.slice(172, 194))
    : [
        drive.z,
        drive.y,
        idler.z,
        idler.y,
        +src.right,
        ...cal,
        +hub,
        +(cal[3] > 0 && !/^-- TW-COM manual$/m.test(src.lua)),
        ...ride,
        ...height,
        driveMode,
        volume,
        ...train,
      ];
  const requestedTrain = settings.slice(19, 22);
  if (train[0] < 0 ? train.some((v, i) => v !== requestedTrain[i]) : !validDrivetrain(requestedTrain))
    throw Error("drivetrain settings");
  if (
    volume < 0
      ? settings[18] !== -1
      : !Number.isInteger(settings[18]) || settings[18] < 0 || settings[18] > 100
  )
    throw Error("track volume");
  if (driveMode < 0 ? settings[17] !== -1 : ![0, 1, 2].includes(settings[17])) throw Error("drive mode");
  const mode = settings[15],
    span = settings[16];
  if (
    (height[0] === -1 ? mode !== -1 : ![0, 1].includes(mode)) ||
    !Number.isFinite(span) ||
    span < 0 ||
    span > 1024 ||
    (mode !== 1 && span)
  )
    throw Error("height mode");
  const requested = settings.slice(11, 15);
  if (ride[0] ? !validRide(requested) : requested.length !== 4 || requested.some((x) => x !== 0))
    throw Error("ride settings");
  if (![0, 1].includes(settings[10]) || !Number.isFinite(settings[8]) || settings[8] > 0 !== cal[3] > 0)
    throw Error("calibration flags");
  if (
    settings[0] !== drive.z ||
    settings[1] !== drive.y ||
    settings[9] !== +hub ||
    (!hub && settings[4] !== +src.right) ||
    ![0, 1].includes(settings[4])
  )
    throw Error("fixed hub");
  const header = edits.length > 412 + 6 * 30 ? rowStart : edits.length > 194 + 6 * 30 ? 412 : 194;
  const n = edits.length ? (edits.length - header) / 6 : src.n;
  const opts =
    header === rowStart ? Array.from(edits.subarray(194, rowStart)) : originalOptions(src, drive, idler);
  opts[axleField.hasSuspensionPort] = Number(src.b.xml.includes('label="Suspension Control"'));
  if (header === 412) opts.splice(0, 218, ...edits.slice(194, 412));
  const width = edits.length ? edits[0] : src.width,
    sag = edits.length ? edits[1] : src.sag;
  if (!Number.isInteger(n) || n < 2 || n > 30 || !(width >= 0.1 && width <= 3 && sag >= 0 && sag <= 1))
    throw Error("range");
  // Retain the original count on read so an old Hub can be marked for re-apply.
  // Always derive it from the edited geometry on preview and bake.

  if (n !== src.n && !src.lua.includes("owners={N+1,1,N,N+2}")) throw Error("fixed count");
  const enabled = edits.length ? !!edits[2] : src.wheels.length > src.n + 2;
  if (edits.length && (!Number.isInteger(edits[3]) || edits[3] < 0 || edits[3] > 28))
    throw Error("roller count");
  const read = (i, role) => fromValues(edits.subarray(i, i + 6), role);
  const rollers = edits.length
    ? Array.from({ length: edits[3] }, (_, i) => read(4 + i * 6, "return"))
    : returnData(src);
  const roads = edits.length
    ? Array.from({ length: n }, (_, i) => read(header + i * 6, "road"))
    : src.wheels.slice(0, n);
  if (enabled && !rollers.length) throw Error("missing rollers");
  if (roads.some((w, i) => i && (w.z < roads[i - 1].z || (!opts[218] && w.z === roads[i - 1].z))))
    throw Error("order");
  const ends = [
    { ...drive, r: opts[0], width: opts[1], x: opts[2] },
    { ...idler, r: opts[4], width: opts[5], x: opts[6], z: settings[2], y: settings[3] },
  ].sort((a, b) => a.z - b.z);
  if (
    !opts[218] &&
    enabled &&
    edits.length &&
    rollers.some((w, i) => {
      const old = src.wheels[src.n + 2 + i];
      return old?.z !== w.z && (w.z <= ends[0].z || w.z >= ends[1].z);
    })
  )
    throw Error("upper row outside endpoints");
  const wheels = [...roads, ...ends, ...(enabled ? rollers : [])];
  const plan = axleLayout(wheels, n, opts, width);
  validate(wheels, plan.discs, plan.mode > 0);
  if (hub && train[0] >= 0 && (edits.length || bake))
    settings[20] = (plan.sprung * 10.5 + (plan.fixed - 2) * 20) / 10.5;
  if (bake) return bakeLayout(src, wheels, n, width, sag, enabled, rollers, settings, drop, opts, plan);
  const sign = settings[4] ? -1 : 1,
    center = sign * beltCenterX(width);
  const data = [
    n,
    wheels.length,
    width,
    sag,
    settings[4],
    Number(enabled),
    rollers.length,
    ...settings,
    native && !pending ? revision : +pending,
  ];
  for (const w of rollers) data.push(...asValues(w));
  for (const w of roads) data.push(w.z, w.y, w.r, w.width, w.travel, w.x);
  data.push(...opts);
  for (const w of plan.discs.concat(plan.details)) {
    const x = center + sign * w.x;
    data.push(
      w.role === "drive" ? 2 : 0,
      w.r,
      ...matrix(
        x,
        w.y,
        w.z,
        w.r / (w.role === "drive" ? 0.338 : 0.325),
        w.width / (w.role === "drive" ? 0.21 : 0.19)
      )
    );
  }
  const struts = armFrames(plan, sign);
  for (const m of struts) data.push(0, 0, ...m);
  const path = plan.advanced ? routePath(plan, sag) : sagPath(wheels, sag);
  const edges = path
    .map((a, i) => {
      const b = path[(i + 1) % path.length];
      return { a, b, len: Math.hypot(b.y - a.y, b.z - a.z) };
    })
    .filter((e) => e.len > 1e-9);
  const length = edges.reduce((s, e) => s + e.len, 0),
    count = Math.round(length / plan.pitch);
  const links = count * (plan.link === 2 ? 2 : 1),
    discTotal = plan.discs.length + plan.details.length + struts.length;
  if (count < 1 || links + discTotal > 512) throw Error("part count limit");
  // Legacy parts still bake a single full-detail preview. Hubs fit the ghost at Apply.
  if (edits.length && !hub) {
    const vertices = (name) => assets[name][8] + 256 * assets[name][9];
    const size =
      vertices("stock_drive.mesh") +
      (discTotal - 1) * vertices("stock_roller.mesh") +
      links * vertices("stock_link.mesh");
    if (size > 65535) throw Error("preview mesh limit");
  }
  let start = 0,
    j = 0;
  for (let i = 0; i < count; i++) {
    const s = (i * length) / count;
    while (j < edges.length - 1 && start + edges[j].len < s) start += edges[j++].len;
    const { a, b, len } = edges[j],
      dy = (b.y - a.y) / len,
      dz = (b.z - a.z) / len;
    if (plan.advanced) {
      for (const m of plateFrames(
        plan,
        width,
        beltCenterX(width),
        a.y + dy * (s - start),
        a.z + dz * (s - start),
        dy,
        dz
      )) {
        m[12] *= sign;
        data.push(1, 0, ...m);
      }
      continue;
    }
    data.push(
      1,
      0,
      0,
      dy * (plan.pitch / 0.28),
      dz * (plan.pitch / 0.28),
      0,
      width / 0.25,
      0,
      0,
      0,
      0,
      dz,
      -dy,
      0,
      center,
      a.y + dy * (s - start),
      a.z + dz * (s - start),
      1
    );
  }
  // The workbench draws the currently loaded BIN even during an edit.
  // Divide by its dimensions, not those of the draft being previewed.
  if (src.fit) {
    for (let p = 30 + 6 * (n + rollers.length) + optSize; p < data.length; p += 18) {
      const dim = src.fit[data[p]][0];
      for (let k = 0; k < 3; k++) for (let j = 0; j < 3; j++) data[p + 2 + 4 * k + j] /= dim[k];
    }
  }
  return Float64Array.from(data);
}

// Geometry entry point. Inputs are workbench buffers and typed numerical settings.
function compileTrack(b, p, write, d) {
  return trackGeometry(new Uint8Array(b), new Float64Array(p), write, new Float64Array(d), true).buffer;
}
