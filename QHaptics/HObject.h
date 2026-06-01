#ifndef H_OBJECT_H
#define H_OBJECT_H

#include "QHaptics/GObject.h"

class HObject : public GObject{
protected:
	HLuint shapeId;
	HLfloat stiffness;	//The hardness of the material (0:Squishiest, 1:Stiffest)
	HLfloat damping;	//Reduces the springiness (0: most springy, 1: least amount as provided by device)
	HLfloat static_friction;  //Amount of Friction when against surface and moving from complete stop (0: frictionless, 1: most friction possibly provided by device)
	HLfloat dynamic_friction; //Amount of Friction when against surface and moving...already in motion (0: frictionless, 1: most friction possibly provided by device)
	HLfloat snap_distance;	  //Amount of Distance from the object to apply the spring force (when greater than this distance...no force)
	bool touchable;
	HLenum touchModel;
public:
	HObject();
	HObject(GLuint basicDList);
	HObject(GLMmodel* amodel);
	HObject(GLMmodel* amodel, GLuint atexture_id);
	HObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture);
	void setStiffness(float astiffness);
	void setDamping(float adamping);
	void setStaticFriction(float staticF);
	void setDynamicFriction(float dynamicF);
	void setSnapDistance(float snapD);
	void setTouchable(bool isTouch);
	void setTouchModel(HLenum tm);
	void setAllHapticControl(float stiff, float damp, float staticF, float dynamicF, float snapD);	
	HDdouble getDamping();
	HDdouble getStiffness();
	HDdouble getStaticFriction();
	HDdouble getDynamicFriction();
	void drawHaptic();
	HLuint getShapeId();
	bool isTouchable();

protected:
	void initializeHapticControl();
};

#endif