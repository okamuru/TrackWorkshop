// Align the belt inner edge with the solid origin voxel vehicle-side face (+0.125 m).
export function beltCenterX(width){return .125-width/2;}
export function mountedWheels(wheels,width){const dx=beltCenterX(width);return wheels.map(w=>({...w,x:w.x+dx}));}
