#ifndef INTERACTIVE_OBJECT_H
#define INTERACTIVE_OBJECT_H

#include "QHaptics/CollisionObject.h"

class InteractiveObject : public CollisionObject{
protected:
	bool movable;
	bool moving;
	float mass;
public:
	InteractiveObject();
	InteractiveObject(GLuint basicDList);
	InteractiveObject(GLMmodel* amodel);
	InteractiveObject(GLMmodel* amodel, GLuint atexture_id);
	InteractiveObject(GLMmodel* amodel, GLuint atexture_id, bool multi_texture);	

	void initializeInteractiveVars();
	void setMovable(bool isMove);
	virtual void grab();
	virtual void release();
	bool isMoving();
	bool isMovable();
	virtual void updateGraphicTransform();
};

#endif