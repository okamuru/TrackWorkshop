// Regression checks use screen coordinates from the 900 px test fixture.
 localClick(40,198);localClick(300,233);page(29);
 auto rowBefore=draw();
 point=screen(2);
 REQUIRE(send(TW_DOWN,point[0],point[1])==TW_USED&&status().dragging);
 REQUIRE(send(TW_MOVE,point[0]+2,point[1]-15,0,1)==TW_USED);
 REQUIRE(send(TW_UP)==TW_USED&&status().tab==29&&status().linked);
 auto rowAfter=draw();
 for(int side=0;side<2;side++)for(int j=0;j<11;j++){
  auto &a=rowBefore.parts[side][j].vehicleTransform;
  auto &b=rowAfter.parts[side][j].vehicleTransform;
  REQUIRE(std::abs(a[14]-b[14])<1e-8);
  REQUIRE(j<6?b[13]>a[13]+.03:std::abs(a[13]-b[13])<1e-8);
 }
 localClick(230,24);REQUIRE(status().selected==1&&status().dirty);
 REQUIRE(send(TW_UNDO)==TW_USED&&!status().dirty);
 localClick(150,24);REQUIRE(status().selected==0);
 localClick(260,350);type("13");localClick(180,198);
 REQUIRE(status().tab==23&&!status().typing&&status().dirty);
 REQUIRE(std::abs(draw().parts[0][1].vehicleTransform[14]-rowBefore.parts[0][1].vehicleTransform[14]-.013)<1e-8);
 REQUIRE(send(TW_UNDO)==TW_USED);
 localClick(227,198);localClick(260,370);type("0.00001");
 REQUIRE(send(TW_ENTER)==TW_REJECTED&&status().typing);type("\b1");
 REQUIRE(send(TW_ENTER)==TW_REJECTED);type("\b\b1");REQUIRE(send(TW_ENTER)==TW_USED);
 REQUIRE(send(TW_UNDO)==TW_USED);
 puts("PASS whole row drag, locked direction, anchors, paired side swap, undo, tab commit, precision");
 localClick(182,233);page(26);
 localClick(330,270);REQUIRE(status().dirty);
 localClick(135,370);REQUIRE(status().dirty);
 REQUIRE(send(TW_UNDO)==TW_USED&&send(TW_UNDO)==TW_USED&&!status().dirty);
 puts("PASS grip reset retained on grip page");
 localClick(29,409);REQUIRE(twEditorPanel(e,&panel));savePanel(panel,"small-detail.bmp");
 REQUIRE(send(TW_ESCAPE)==TW_USED&&!status().dirty);
 localClick(138,410);REQUIRE(status().dirty&&status().linked);
 REQUIRE(twEditorPanel(e,&panel));savePanel(panel,"small-grip.bmp");
 localClick(230,24);REQUIRE(status().selected==1&&status().dirty);
 REQUIRE(send(TW_UNDO)==TW_USED&&!status().dirty);
 localClick(150,24);REQUIRE(status().selected==0);
 puts("PASS Stock Small grip details, linked enable and mirrored undo");
 localClick(180,198);localClick(100,232);page(7);
 localClick(249,232);page(30);localClick(152,353);REQUIRE(status().dirty); // hold ride height
 localClick(110,232);page(7);localClick(330,270);REQUIRE(status().dirty);
 localClick(179,232);page(11);
 localClick(330,357); // individual damping remains editable
 REQUIRE(status().dirty);
 REQUIRE(send(TW_UNDO)==TW_USED&&send(TW_UNDO)==TW_USED&&send(TW_UNDO)==TW_USED&&!status().dirty);
 puts("PASS hold height toggle, global spring, axle damping, undo");
