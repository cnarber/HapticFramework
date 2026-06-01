#include "QHaptics/HObject.h"

void HObject::initializeHapticControl(){
	type = G_OBJECT_TYPE::HAPTIC; 
	shapeId = hlGenShapes(1);
	stiffness = 1;
	damping = 1;
	dynamic_friction=0;
	static_friction=0;
	snap_distance = 1;
	touchable = true;
	touchModel = HL_CONTACT;
}

HObject::HObject():GObject(){initializeHapticControl();}
HObject::HObject(GLuint basicDList):GObject(basicDList){initializeHapticControl();}
HObject::HObject(GLMmodel* amodel):GObject(amodel){initializeHapticControl();}
HObject::HObject(GLMmodel* amodel, GLuint atexture_id):GObject(amodel,atexture_id){initializeHapticControl();}
HObject::HObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture):GObject(amodel,atexture_id,multi_texture){
	initializeHapticControl();
}
bool HObject::isTouchable(){return touchable;}
void HObject::setStiffness(float astiffness){stiffness = astiffness;}
void HObject::setDamping(float adamping){damping = adamping;}
void HObject::setStaticFriction(float staticF){static_friction = staticF;}
void HObject::setDynamicFriction(float dynamicF){dynamic_friction = dynamicF;}
void HObject::setSnapDistance(float snapD){snap_distance = snapD;}
void HObject::setTouchModel(HLenum tm){touchModel = tm;}

HLuint HObject::getShapeId(){return shapeId;}

void HObject::setAllHapticControl(float stiff, float damp, float staticF, float dynamicF, float snapD){
	stiffness = stiff;
	damping = damp;
	static_friction = staticF;
	dynamic_friction = dynamicF;
	snap_distance = snapD;
}

void HObject::setTouchable(bool isTouch){touchable = isTouch;}

void HObject::drawHaptic(){
	if(!touchable) return;
	hlTouchModel(touchModel); //Contact the object
	hlTouchableFace(HL_FRONT); //Touchable face is the front, since using forward face culling

	hlBeginShape(HL_SHAPE_FEEDBACK_BUFFER, shapeId);
		hlMaterialf(HL_FRONT_AND_BACK, HL_STIFFNESS, stiffness);
		hlMaterialf(HL_FRONT_AND_BACK, HL_DAMPING, damping);
		hlMaterialf(HL_FRONT_AND_BACK, HL_DYNAMIC_FRICTION, dynamic_friction);
		hlMaterialf(HL_FRONT_AND_BACK, HL_STATIC_FRICTION, static_friction);
		hlMaterialf(HL_FRONT_AND_BACK, HL_SNAP_DISTANCE, snap_distance);

		drawGraphic();
	hlEndShape();
}

HDdouble HObject::getDamping(){return damping;}
HDdouble HObject::getStiffness(){return stiffness;}
HDdouble HObject::getStaticFriction(){return static_friction;}
HDdouble HObject::getDynamicFriction(){return dynamic_friction;}