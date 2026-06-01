#ifndef QHAPTICWIDGET_H
#define QHAPTICWIDGET_H

#include "QHaptics/ObjectScene.h"
#include "QHaptics/TrajectoryScene.h"

/*********************************************************************
 * --- STRUCTS and TYPEDEFS used constantly with haptics ---
 *********************************************************************/
typedef struct
{
    hduVector3Dd position;
	hduVector3Dd force;
    HDdouble transform[16];
	hduVector3Dd gimbal;
} HapticDeviceState;

/*********************************************************************
 * --- Widget DECLARATION ---
 *********************************************************************/

class QHapticWidget : public QGLWidget
{
        Q_OBJECT

public:
        QHapticWidget( QWidget *parent=0, int msTick=33);
		~QHapticWidget();

protected:
		virtual void intializeVariables();

		//Haptic virtual functions
		virtual void initializeHaptic();
		virtual void updateWorkspace();
		virtual void drawCursor();
		virtual void intializeCallbacks();
		virtual void stopCallbacks();
		virtual void paintShadowedHapticScene();
		virtual void paintNonShadowedHapticScene();

		//GL virtual functions
		virtual void initializeGL();
        virtual void resizeGL( int width, int height );
        virtual void paintGL();
		virtual void paintShadowedScene(int pass);
		virtual void paintNonShadowedScene();
		virtual void paintHaptics();
		virtual void createDisplayListsModels();
		virtual void loadTextures();
		virtual void initializeCameraandLight();

		//Clean-up virtual function
		virtual void cleanUp();
		virtual void closeEvent(QCloseEvent *);
		
		//Functions used to turn on/off shadows and modeling (not virtual since they have specific requirements
		//whether or not shadows/models can be turned on, and what needs to be done if they are (See C++ file for details)
		bool isShadowsOn(){return shadowsEnabled;}
		bool isModelingOn(){return modelingEnabled;}
		void turnShadowsOnOff(bool toBeOn);
		void turnModelingOnOff(bool toBeOn);

		//Setting of other variables...
		void changeShadowMapSize(int size);
		void changeCursorScalingFactor(double factor);

		//Utility functions (not virtual since they are specialized)
		int loadBitmap(char *filename);
		void multiplyMatrix4x4(GLfloat* mat1, GLfloat *mat2, GLfloat *result);
		void hapticFeelFrom (HLdouble handx, HLdouble handy, HLdouble handz, 
							 HLdouble centerx, HLdouble centery, HLdouble centerz,
							 HLdouble upx, HLdouble upy, HLdouble upz);

protected slots:
        virtual void updateTick();

public slots:
		virtual void setModeling(bool);
		virtual void setShadows(bool);
		virtual void setShadowMapSize(int);
		virtual void setCursorScalingFactor(double);	
		virtual void setBackgroundColor();
		virtual void setCursorColor();
		virtual void setTargetTrajColor();
		virtual void setTrajIndicatorColor();
		virtual void setCurrentTrajColor();
		virtual void setTargetTrajWidth(double);
		virtual void setCurrentTrajWidth(double);
		virtual void setTargetTrajMagBasedOnOff(bool);
		virtual void setCurrentTrajMagBasedOnOff(bool);
		virtual void setTargetTrajVisibilityOnOff(bool);
		virtual void setCurrentTrajVisibilityOnOff(bool);
		virtual void browseForTargetLoadFile();
		virtual void browseForTargetSaveFile();
		virtual void browseForAccuracySaveFile();
		virtual void browseForIndicatorLoadFile();
		virtual void loadIndicatorObj();
		virtual void setIndicatorScale(double);
		virtual void toggleIndicatorVisibility(bool);
		virtual void updateIndicatorLoadPath(QString s);
		virtual void updateTargetSavePath(QString s);
		virtual void saveNewTarget();
		virtual void updateAccuracySavePath(QString s);
		virtual void saveNewAccuracy();
		virtual void updateTargetLoadPath(QString s);
		virtual void loadTarget();
		virtual void clearCurrentTraj();	
		virtual void setGuidanceMode(bool isOn);
		virtual void setTrainingOrCollection(bool isOn);
		virtual void calcAccuracy();
		virtual void toggleAutoAcc(bool);
		virtual void emptyPasses();

signals:
	    virtual void shadowsChanged(bool);
		virtual void modelingChanged(bool);
		virtual void shadowSizeChanged(int);
		virtual void cursorScaleChanged(double);
		virtual void targetFileLoadTextChange(QString);
		virtual void targetFileSaveTextChange(QString);
		virtual void postAccuracy(QString);
		virtual void accuracyFileSaveTextChange(QString);
		virtual void indicatorLoadTextChange(QString);
// Attributes/Variables
//protected:
public:
		//SCENE MANAGERS
		TrajectoryScene trajScene;
		ObjectScene objScene;
protected:

		//Handle to the haptic
        HHD hHD;
		HHLRC hHLRC;
		//Timer for animation effects
		QTimer *m_timer;
		int timerInterval;
		//Haptic scaling variables
		HDdouble workspacemodel[16];
		double gCursorScale;
		double cursorColor[3];
		float nearDist, farDist;	   //needed for the haptic viewing buffer
		float viewBuffer;			   //the near and far buffer for haptic mapping
		float fov;					   //the field of view for the camera
		hduMatrix hapticToGraphicTransform;
		//Cursor positional/force information
		HapticDeviceState state;
		hduVector3Dd tipOffset;
		bool useHapticRenderHL;
		QString targetTrajSavePath, targetTrajLoadPath, accuracyTrajSavePath, startIndicatorLoadPath;
		float backR, backG, backB;

		//Display List for Cursor
		GLuint gCursorDisplayList;

		//Maintenance for display lists
		bool bDispListsSet;		

		//Shadowing Variables
		GLuint shadowMapTexID;
		int windowWidth, windowHeight; //needed with the camera's viewport, when switching b/w light and camera
		GLfloat cameraPosition[3];
		GLfloat cameraNormal[3];
		GLfloat cameraTarget[3];
		//The following is the base lighting for the scene, to be used in both Shadowed and Non-Shadowed viewing (will be used for shadow calculations)
		GLfloat baseLightPosition[4];
		GLfloat baseLightNormal[3];
		GLfloat baseLightTarget[3];
		GLfloat baseLightDiff[4];
		GLfloat baseLightSpec[4];
		GLfloat baseLightAmb[4]; //Ambient light source to use for shadowing, this is also the lighting to use on shadowed surfaces
		GLfloat baseLightFrustrum[4]; //values are set in the constructor used for depth rendering from the light, can be reset in base class, and reinitialized (initializeGL)
		GLfloat blackLight[4]; //empty light (all 0s) used, for turning off specular lighting in shadow pass

		//Light and Camera Matrices used when switching between depth rendering (shadow mapping)
		GLfloat lightProjectionMatrix[16];
		GLfloat lightViewMatrix[16];
		GLfloat cameraProjectionMatrix[16];
		GLfloat cameraViewMatrix[16];
		GLfloat biasMatrix[16]; //Matrix used when translating from light view into the camera view (used in generating the texture coordinates)

//These variables are set to private since their values should only be changed through
//the use of correlated functions
private:
		//Variables used in denoting the GL Extensions (use and availability)
		bool shadowsEnabled, shadowsAvailable, modelingEnabled, modelingAvailable;
		//Other variables that have some constraints on them, so that mutator methods should be used
		double cursorScalingFactor;		
		double trackingWidth;		
		int shadowMapSize;
		bool widgetInitialized;
};

static HDCallbackCode HDCALLBACK copyHapticDeviceState(void *pUserData)
{
    HapticDeviceState *pState = (HapticDeviceState *) pUserData;

    hdGetDoublev(HD_CURRENT_POSITION, pState->position);
    hdGetDoublev(HD_CURRENT_TRANSFORM, pState->transform);

	hdGetDoublev(HD_CURRENT_FORCE, pState->force);
	hdGetDoublev(HD_CURRENT_GIMBAL_ANGLES, pState->gimbal);

    return HD_CALLBACK_DONE;
}

#endif // HAPTICWIDGET_H