#include "QHaptics/QHapticWidget.h"

/*
 * Constructor, should be called by sub-class (it calls initialization of GL and Haptic)
 * therefore these calls do not need to be made in sub-class
 */ 
QHapticWidget::QHapticWidget( QWidget *parent, int msTick): QGLWidget( parent ){
	widgetInitialized = false;

	//Initialize the update protocol for openGL...behaves like IDLE - default is 33 ms (i.e. ~30 frames per second)
	timerInterval = msTick;
    if( timerInterval == 0 )
            m_timer = 0;
    else
    {
            m_timer = new QTimer( this );
            connect( m_timer, SIGNAL(timeout()), this, SLOT(updateTick()));
            m_timer->start( timerInterval );
    }

	windowWidth = windowHeight = 1; //default to 1 to avoid division by 0

	//Default the cursor scale to identity
	gCursorScale = 1.0;
	cursorScalingFactor = 1.0;

	//Default values for the camera's frustrum
	nearDist = 1;
	farDist = 29;
	viewBuffer = 9;
	fov = 45;

	//DisplayLists are not created yet
	bDispListsSet = false;
	useHapticRenderHL=true;
	trackingWidth = 0.1;

	//Before Initializing GLEW, a rendering context for GL must be achieved...call makeCurrent()
	this->makeCurrent();
	GLenum err = glewInit();
	//Default the extension variables to say that they are not supported...checking support follows
	shadowsEnabled = shadowsAvailable = modelingEnabled = modelingAvailable = false;
	//If extensions are available, automatically turn on the support
	//variables are protected so Slots of subclasses can be used to modify whether or not these 
	//flags are set to On, by using the supplied functions.
	if (GLEW_OK == err){
	    // GLEW Initialized properly can check for specific extensions
		// Only support shadows if multi-texturing is allowed
		if(GLEW_ARB_depth_texture && GLEW_ARB_shadow && GLEW_ARB_multitexture){
			shadowsEnabled = shadowsAvailable = true;
		}
		//The vertex arrays are used in GLM when drawing a loaded model
		//only allow models if the extension is available for the system
		if(GLEW_EXT_compiled_vertex_array){
			modelingEnabled = modelingAvailable = true;
		}
	}

	///////////////////////////////////////
	// Shadowing variables Initialization
	///////////////////////////////////////
	shadowMapSize = 512;
	biasMatrix[0]=0.5f; biasMatrix[1]=0.0f; biasMatrix[2]=0.0f; biasMatrix[3]=0.0f;
	biasMatrix[4]=0.0f; biasMatrix[5]=0.5f; biasMatrix[6]=0.0f; biasMatrix[7]=0.0f;
	biasMatrix[8]=0.0f; biasMatrix[9]=0.0f; biasMatrix[10]=0.5f; biasMatrix[11]=0.0f;
	biasMatrix[12]=0.5f; biasMatrix[13]=0.5f; biasMatrix[14]=0.5f; biasMatrix[15]=1.0f;

	blackLight[0]=blackLight[1]=blackLight[2]=blackLight[3]=0;
}

/*
 * Deconstructor will clean up any haptic calls...
 * TODO: fix for deleting contained widgets
 */
QHapticWidget::~QHapticWidget(){
	cleanUp();
}

/*
 * Virtual function set up to be called first in constructor, all variables that need to be initialized before further processing shoud
 * be set up in a reimplemented version
 */
void QHapticWidget::intializeVariables(){
	//NoOp should be reimplemented in subclasses for any variables that must be initialized before any other processing
}

/*
 * Initializes the base light parameters and camera settings, these can be modified in a sub-class...rather than re-implementing base classes constructor
 */
void QHapticWidget::initializeCameraandLight(){
	//Specular Light is not utilized at the moment
	baseLightSpec[0]=baseLightSpec[1]=baseLightSpec[2]=baseLightSpec[3]=0; 
	baseLightAmb[0]=0.1f; baseLightAmb[1]=0.1f; baseLightAmb[2]=0.1f; baseLightAmb[3]=1.0f;
	baseLightDiff[0]=0.9f; baseLightDiff[1]=0.9f; baseLightDiff[2]=0.9f; baseLightDiff[3]=1.0f;
	//have the light's frustrum match the camera's with the exception of the aspect which should be one, since the texture rendered is a square
	baseLightFrustrum[0]=1*fov; baseLightFrustrum[1]=1.0f; baseLightFrustrum[2]=nearDist; baseLightFrustrum[3]=2*farDist;
	
	/////////////////////////////////////////////////////////////////////
	//Light and Camera settings for viewing (useful for shadows and view)
	//Calculate the middle of the scene, where the eye/light to look at
	float frustrumMid = -(nearDist+farDist)/2;

	//Be careful not to move the light too far from the scene...it's lighting will not have as much of an effect
	baseLightPosition[0]=2.0f; baseLightPosition[1]=0.0f; baseLightPosition[2]=5.0f; baseLightPosition[3]=0.0f;
	baseLightNormal[0] = 0.0f; baseLightNormal[1] = 1.0f; baseLightNormal[2] = 0.0f;
	baseLightTarget[0] = 0.0f; baseLightTarget[1] = 1.0f; baseLightTarget[2] = frustrumMid;

	//Camera Position setting
	cameraPosition[0]=0; cameraPosition[1]=0; cameraPosition[2]=0;
	cameraNormal[0]=0; cameraNormal[1]=1; cameraNormal[2]=0;
	cameraTarget[0]=0; cameraTarget[1]=0; cameraTarget[2]=frustrumMid;

}

/*
 * Initializes the default haptic device (only handles one device at a time)...must be reimplemented for that
 * functionality, but for most applications, this method will not need to be modified.
 */
void QHapticWidget::initializeHaptic(){
	HDErrorInfo error;
	
	// Initialize the default haptic (if fails, you must use haptic configuration provided via Sensable)
    hHD = hdInitDevice(HD_DEFAULT_DEVICE);
    if (HD_DEVICE_ERROR(error = hdGetError())) {
        hduPrintError(stderr, &error, "Failed to initialize haptic device");
        exit(-1);
    }
    
	// With device initialized, make it have context/focus
	hdMakeCurrentDevice(hHD);
	if (HD_DEVICE_ERROR(error = hdGetError())) {
        hduPrintError(stderr, &error, "Failed make default haptic device have context");
        exit(-1);
    }

	// If current device doesn't have forces activated (shouldn't since intialized devices are defaulted to be off
	// i.e. if statement should always run...it is here for coverage) force is not actually activated until
	// scheduler is started
	if(!hdIsEnabled(HD_FORCE_OUTPUT)) {
		hdEnable(HD_FORCE_OUTPUT);
	}
	if (HD_DEVICE_ERROR(error = hdGetError())) {
        hduPrintError(stderr, &error, "Failed to intialize forces for current haptic");
        exit(-1);
    }

	if(useHapticRenderHL){
		// Create a Rendering Context for the device being used
		hHLRC = hlCreateContext(hHD);
		if (HD_DEVICE_ERROR(error = hdGetError())) {
			hduPrintError(stderr, &error, "Failed to intialize the rendering context");
			exit(-1);
		}

		// Making the newly created rendering context have focus (only one may have focus at a time)
		hlMakeCurrent(hHLRC);
		if (HD_DEVICE_ERROR(error = hdGetError())) {
			hduPrintError(stderr, &error, "Failed to give the rendering context focus");
			exit(-1);
		}  
	}

	// Calls the virtual function to intialize syncronous and asycronous functions
	intializeCallbacks();

	// Initialize & Start the scheduler thread for haptic handling
	hdStartScheduler();	
	if (HD_DEVICE_ERROR(error = hdGetError())) {
        hduPrintError(stderr, &error, "Failed to start the scheduler");
        exit(-1);
    } 
}

/*
 * Function to be reimplemented in subclass for all callback intialization...
 * Scenes must initialize their effect callbacks here
 * Callbacks are used for each tick (~1000 Hz), or for button presses
 */
void QHapticWidget::intializeCallbacks(){
	hdBeginFrame(hHD);
	trajScene.calcForceClamp();
	objScene.setDeviceMaxValues();
	char* name = (char*)hdGetString(HD_DEVICE_MODEL_TYPE);

	hdEndFrame(hHD);	

	if(strcmp(name, "Phantom OMNI")){
		tipOffset.set(0,0,-40);
	}

	trajScene.setTipOffset(tipOffset);
}

/*
 * Function to be reimplemented in subclass for all callback termination...
 * Callbacks are used for each tick (~1000 Hz), or for button presses
 */
void QHapticWidget::stopCallbacks(){
	objScene.endForceEffect();
	trajScene.endForceEffect();
}

/*
 * Extending function that cleans up device
 * All reimplementing classes, must include both of these calls
 */
void QHapticWidget::closeEvent(QCloseEvent * qce){
	cleanUp();
	qce->accept();
}

/*
 * Function that should be reimplemented if new devices/contexts are used
 * Or any other clean-up is done (this should be modified rather than the closeEvent)
 */
void QHapticWidget::cleanUp(){
	// Stop Scheduler
	hdStopScheduler();

	// Calls the virtual function to stop syncronous and asycronous functions
	stopCallbacks();

	// Free up the haptic rendering context.
	if(useHapticRenderHL){
		hlMakeCurrent(NULL);
		if (hHLRC != NULL)
		{
			hlDeleteContext(hHLRC);
		}
	}
    // Free up the haptic device.
    if (hHD != HD_INVALID_HANDLE)
    {
        hdDisableDevice(hHD);
    }
}

/*
 * Function to update the mapping transform between haptic workspace and viewing workspace
 * using the built-in function to map from modelview/projection to haptic workspace. 
 * i.e. there is an equivalence between viewing space and haptic (cannot see outside workspace)
 * In order to fix this a different(custom) transform must be used. (reimplement in sub-class to do this)
 */
void QHapticWidget::updateWorkspace(){
	//load up camera information (based off of the buffer)
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(fov, (float)windowWidth/windowHeight, nearDist+viewBuffer, farDist-viewBuffer);
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(cameraViewMatrix);
	glViewport(0, 0, windowWidth, windowHeight);

	HDdouble screenTworkspace;
	GLdouble modelview[16];
    GLdouble projection[16];
    GLint viewport[4];
	hduMatrix identity;

	//Querying GL for the viewing transforms
    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);
	glGetIntegerv(GL_VIEWPORT, viewport);

	//Get the transformation from Haptic to Graphic
	hduMapWorkspaceModel(modelview, projection, hapticToGraphicTransform);

	if(useHapticRenderHL){
		//Lock the HL's touchspace to match that of the hpatic drawing space (new projection including buffer)
		hduMatrix tw, vt;		
		
		hlMatrixMode(HL_TOUCHWORKSPACE);
		hlLoadIdentity();				
		hluFitWorkspace(projection);

		hlMatrixMode(HL_VIEWTOUCH);
		hlLoadIdentity();
		hapticFeelFrom(cameraPosition[0], cameraPosition[1], cameraPosition[2],
				cameraTarget[0], cameraTarget[1], cameraTarget[2],
				cameraNormal[0], cameraNormal[1], cameraNormal[2]);
		
		hlGetDoublev(HL_TOUCHWORKSPACE_MATRIX, tw);
		hlGetDoublev(HL_VIEWTOUCH_MATRIX, vt);
		hluModelToWorkspaceTransform(modelview,vt,tw,hapticToGraphicTransform);

		hapticToGraphicTransform.invert();
	}

	//Update scene managers to have the correct transform
	trajScene.setHapticToGraphicWorkspace(hapticToGraphicTransform);
	objScene.setHapticToGraphicWorkspace(hapticToGraphicTransform);

	// Compute the scale needed to display the cursor of a particular size in screen coordinates.
	// based off of viewing volume, not haptic drawing (i.e. w/o clipping buffer)
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(cameraProjectionMatrix);
	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(cameraViewMatrix);

	glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);

	//NOTE: the scale is viewport independent, meaning the cursor will rescale to be the same size whether the
	//window is small or maximized, you can fix this by having a constant viewport mapped to this scaling function
    screenTworkspace = hduScreenToWorkspaceScale(
        modelview, projection, viewport, hapticToGraphicTransform);
	
	//Adjusting the scale to be "pretty"
    gCursorScale = 10 * screenTworkspace * cursorScalingFactor;
}

/*
 * Function for the QGLWidget callback on resizing...recompute the viewing volume
 * NOTE: this is called initially when widget is created.
 */
void QHapticWidget::resizeGL(int width, int height){

	//Copy over the new width and height into the variables for use when switching back to teh camera
	windowWidth=width; windowHeight=height;

	//Update the camera's projection matrix
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();
	gluPerspective(fov, (float)windowWidth/windowHeight, nearDist, farDist);
	glGetFloatv(GL_MODELVIEW_MATRIX, cameraProjectionMatrix);
	glPopMatrix();

	//Refresh the camera
	glMatrixMode(GL_PROJECTION);
	glLoadMatrixf(cameraProjectionMatrix);

	glMatrixMode(GL_MODELVIEW);
	glLoadMatrixf(cameraViewMatrix);

	glViewport(0, 0, windowWidth, windowHeight);

	//Update the haptic workspace transform using the new view volume
    updateWorkspace();
}

/*
 * Function to initialize OpenGL textures, load them from files into texture_ids
 * can use the utility function loadBitmap(char* filename), which returns the integer id
 * make sure to save the GL generate IDs
 * Reimplement for various applications...currently NoOp
 */
void QHapticWidget::loadTextures(){
}

/*
 * Function to initialize OpenGL for the widget (default is a simple light set, including shadow textures)
 */
void QHapticWidget::initializeGL(){

	if(!widgetInitialized){
		intializeVariables(); //sets up any variables necessary for future steps (needed for sub-classes)
		this->initializeCameraandLight();
	}

	//Load identity modelview
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	//Shading states
	glShadeModel(GL_SMOOTH);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);

	//Depth states
	glClearDepth(1.0f);
	glDepthFunc(GL_LEQUAL);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	glEnable(GL_NORMALIZE); //used to fix surface normals when scaling (GL automatically computes the normalized normals)

	/////////////////////////////////////////////////////////////////////////////////////
	// Shadow Map Creation
	/////////////////////////////////////////////////////////////////////////////////////

	//Create the shadow map texture
	glGenTextures(1, &shadowMapTexID);
	glBindTexture(GL_TEXTURE_2D, shadowMapTexID);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	//Enable shadow comparison
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
	//Shadow comparison should be true (ie not in shadow) if r<=texture
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
	//Shadow comparison should generate an INTENSITY result
	glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_INTENSITY);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowMapSize, shadowMapSize, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, NULL);
	glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE, GL_MODULATE);

	// Load other textures into memory (calling virtual function)
	loadTextures();

	glBindTexture(GL_TEXTURE_2D, shadowMapTexID);

	//Use the color as the ambient and diffuse material
	glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);
	glEnable(GL_COLOR_MATERIAL);
	
	//Calculate & save matrices for redrawing depth for both camera and light
	glPushMatrix();
   
    glLoadIdentity();
    gluPerspective(fov, windowWidth/windowHeight, nearDist, farDist);
	glGetFloatv(GL_MODELVIEW_MATRIX, cameraProjectionMatrix);

	//Now that the near and far planes have been calculated we can initialize the camera position
	glLoadIdentity();
	gluLookAt(cameraPosition[0], cameraPosition[1], cameraPosition[2],
				cameraTarget[0], cameraTarget[1], cameraTarget[2],
				cameraNormal[0], cameraNormal[1], cameraNormal[2]);
	glGetFloatv(GL_MODELVIEW_MATRIX, cameraViewMatrix);
	
	glLoadIdentity();
	gluPerspective(baseLightFrustrum[0], baseLightFrustrum[1], baseLightFrustrum[2], baseLightFrustrum[3]);
	glGetFloatv(GL_MODELVIEW_MATRIX, lightProjectionMatrix);
	
	glLoadIdentity();
	gluLookAt(	baseLightPosition[0], baseLightPosition[1], baseLightPosition[2],
				baseLightTarget[0], baseLightTarget[1], baseLightTarget[2],
				baseLightNormal[0], baseLightNormal[1], baseLightNormal[2]);
	glGetFloatv(GL_MODELVIEW_MATRIX, lightViewMatrix);
	
	glPopMatrix();

	if(!widgetInitialized) this->initializeHaptic();
}

/*
 * Function to be used to redraw the scene...currently clears bits, gathers haptic info, and draws the scene's
 * as specified by shadowed and non-shadowed sections
 */
void QHapticWidget::paintGL(){
	//Create the display lists once this should appear in every subclass, as all
	//subclasses should use display lists for drawing
	if(!bDispListsSet) {
		this->createDisplayListsModels();
		bDispListsSet=true;
		this->resizeGL(this->width(),this->height());
	}	

	hdScheduleSynchronous(copyHapticDeviceState, &state,
                          HD_DEFAULT_SCHEDULER_PRIORITY);

	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); 		
	
	if(shadowsEnabled){
		////////////////////////////////////////////////////////////////////////////
		// First Pass - Depth Rendering from the base light's POV
		////////////////////////////////////////////////////////////////////////////
		
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(lightProjectionMatrix);

		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf(lightViewMatrix);

		//Use viewport the same size as the shadow map
		glViewport(0, 0, shadowMapSize, shadowMapSize);
		
		//TODO: Update for drawing conflicts, currently uses back faces, change to use polygon offsets
		glCullFace(GL_FRONT);
		glColorMask(0, 0, 0, 0); //disable color writes

		//calls virtual function for drawing shadows
		paintShadowedScene(1); 

		glBindTexture(GL_TEXTURE_2D, shadowMapTexID);
		glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, shadowMapSize, shadowMapSize); //copy over depth image into texture map

		////////////////////////////////////////////////////////////////////////////
		// Second Pass - Complete Rendering of the Scene from the Camera POV, moderate lighting
		////////////////////////////////////////////////////////////////////////////
		//reset culling and coloring
		glCullFace(GL_BACK);
		glColorMask(1, 1, 1, 1);
		
		glClear(GL_DEPTH_BUFFER_BIT);
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(cameraProjectionMatrix);

		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf(cameraViewMatrix);

		glViewport(0, 0, windowWidth, windowHeight);

		glLightfv(GL_LIGHT0, GL_POSITION, baseLightPosition);
		glLightfv(GL_LIGHT0, GL_AMBIENT, baseLightAmb);
		glLightfv(GL_LIGHT0, GL_DIFFUSE, baseLightAmb);
		glLightfv(GL_LIGHT0, GL_SPECULAR, blackLight);
		glEnable(GL_LIGHT0);
		glEnable(GL_LIGHTING);
		
		//calls virtual function for drawing shadows
		paintShadowedScene(2); 

		////////////////////////////////////////////////////////////////////////////
		// Third Pass - Complete Rendering of the Scene with texture comparisions to the shadow map
		////////////////////////////////////////////////////////////////////////////
		//Return the base light back to original state for the main pass
		glLightfv(GL_LIGHT0, GL_DIFFUSE, baseLightDiff);
		glLightfv(GL_LIGHT0, GL_SPECULAR, baseLightSpec);

		GLfloat temp[16]; //temp matrix for the multiplication of mapping between light space and camera space
		GLfloat textureMatrix[16]; //final texture matrix mapping
		//bias is needed to map the transformation from [-1,1] to [0,1]
		multiplyMatrix4x4(biasMatrix,lightProjectionMatrix,temp);
		multiplyMatrix4x4(temp,lightViewMatrix,textureMatrix);

		//Bind & enable shadow map texture
		glActiveTextureARB(GL_TEXTURE0_ARB);
		glBindTexture(GL_TEXTURE_2D, shadowMapTexID);
		glEnable(GL_TEXTURE_2D);

		//Set up texture coordinate generation.
		GLfloat row0[]={textureMatrix[0],textureMatrix[4],textureMatrix[8],textureMatrix[12]};
		glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_S, GL_EYE_PLANE, row0);
		glEnable(GL_TEXTURE_GEN_S);

		GLfloat row1[]={textureMatrix[1],textureMatrix[5],textureMatrix[9],textureMatrix[13]};
		glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_T, GL_EYE_PLANE, row1);
		glEnable(GL_TEXTURE_GEN_T);

		GLfloat row2[]={textureMatrix[2],textureMatrix[6],textureMatrix[10],textureMatrix[14]};
		glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_R, GL_EYE_PLANE, row2);
		glEnable(GL_TEXTURE_GEN_R);

		GLfloat row3[]={textureMatrix[3],textureMatrix[7],textureMatrix[11],textureMatrix[15]};
		glTexGeni(GL_Q, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
		glTexGenfv(GL_Q, GL_EYE_PLANE, row3);
		glEnable(GL_TEXTURE_GEN_Q);

		//Enable shadow comparison
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE_ARB, GL_COMPARE_R_TO_TEXTURE);	

		//Shadow comparison should be true (ie not in shadow) if r<=texture
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC_ARB, GL_LEQUAL);

		//Shadow comparison should generate an INTENSITY result
		glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE_ARB, GL_INTENSITY);	

		//Set alpha test to discard false comparisons
		glAlphaFunc(GL_GEQUAL, 0.99f);
		glEnable(GL_ALPHA_TEST);

		paintShadowedScene(3);	

		glDisable(GL_TEXTURE_GEN_S);
		glDisable(GL_TEXTURE_GEN_T);
		glDisable(GL_TEXTURE_GEN_R);
		glDisable(GL_TEXTURE_GEN_Q);

		//Disable textures and texgen
		//glDisable(GL_TEXTURE_2D);
		glActiveTextureARB(GL_TEXTURE0_ARB);
		glDisable(GL_TEXTURE_2D);

		//Restore other states
		glDisable(GL_ALPHA_TEST);
	}

	/*********************************
	 * HAPTICS DRAWING is called here, this will draw both Shadowed and Non-Shadowed haptic scenes, it will
	 * also set-up the lighting scene to adjust for the Non-Shadowed Graphic drawing
	 *********************************/
	this->paintHaptics();

	//Now that all settings regarding the shadow map have been reset the Non-Shadowed parts can be drawn
	//by calling the virtual function
	paintNonShadowedScene();
	
	glDisable(GL_LIGHTING);
}

/*
 * Function used to initialize the haptic scene (haptic rendering context), this is through the hlBeginFrame/EndFrame
 * calls, this should only be done once, if the frame is to be moved, be sure to override this functiona and remove it
 * This function will also adjust the lighting to switch between shadowing and non-shadowing. Thus if the paintGL shadowing 
 * is modified, be sure to adjust thsi function as well to compensate for the changes. This function will make two calls
 * paintShadowedHapticScene, and paintNonShadowedHapticScene. When an item/shape is drawing for haptic feedback: Contact or Constraint
 * make sure it will only be drawn once (otherwise a memory dump will occur and the computer will crash)...to avoid this
 * be sure to use if statements where necessary.
 *
 * This function should not need to be reimplemented, unless paintGL is also reimplemented (otherwise only
 * modify the functions: paintShadowedHapticScene and paintNonShadowedHapticScene
 */
void QHapticWidget::paintHaptics(){
	if(useHapticRenderHL){
		hlBeginFrame(); //begining haptic drawing...DO THIS ONCE & ONLY ONCE for the entire program

		//Checking for shadows being enabled.
		if(shadowsEnabled){
			//paint the haptic shapes (these shapes will be shadowed if, being drawn by teh haptic...i.e. objects being touched/held
			this->paintShadowedHapticScene();
		
			//Turning off shadowing texture generation...
			//NOTE: if shadow construction is modified in the main program, be sure to change it here as well (the inverse)
			glActiveTextureARB(GL_TEXTURE0_ARB);
			glDisable(GL_TEXTURE_2D);
			glDisable(GL_TEXTURE_GEN_S);
			glDisable(GL_TEXTURE_GEN_T);
			glDisable(GL_TEXTURE_GEN_R);
			glDisable(GL_TEXTURE_GEN_Q);

			glDisable(GL_ALPHA_TEST);		
		}

		//Setting up the camera and lighting for non-shadows...i.e. the base scene
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(cameraProjectionMatrix);

		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf(cameraViewMatrix);

		glViewport(0, 0, windowWidth, windowHeight);

		glLightfv(GL_LIGHT0, GL_POSITION, baseLightPosition);
		glLightfv(GL_LIGHT0, GL_AMBIENT, baseLightAmb);
		glLightfv(GL_LIGHT0, GL_DIFFUSE, baseLightDiff);
		glLightfv(GL_LIGHT0, GL_SPECULAR, baseLightSpec);
		glEnable(GL_LIGHT0);
		glEnable(GL_LIGHTING);
		
		//draw the haptics for non-shadows...DO NOT draw the same shape in both Shadowed and Non-Shadowed
		this->paintNonShadowedHapticScene();

		//Look for any haptic events...buttons down, touching objects, etc.
		hlCheckEvents();
		hlEndFrame();
	} else {
		//No Haptic Drawing but still checking for hl events

		if(shadowsEnabled){		
			//Turning off shadowing texture generation...
			//NOTE: if shadow construction is modified in the main program, be sure to change it here as well (the inverse)
			glActiveTextureARB(GL_TEXTURE0_ARB);
			glDisable(GL_TEXTURE_2D);
			glDisable(GL_TEXTURE_GEN_S);
			glDisable(GL_TEXTURE_GEN_T);
			glDisable(GL_TEXTURE_GEN_R);
			glDisable(GL_TEXTURE_GEN_Q);

			glDisable(GL_ALPHA_TEST);		
		}

		//Setting up the camera and lighting for non-shadows...i.e. the base scene
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(cameraProjectionMatrix);

		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf(cameraViewMatrix);

		glViewport(0, 0, windowWidth, windowHeight);

		glLightfv(GL_LIGHT0, GL_POSITION, baseLightPosition);
		glLightfv(GL_LIGHT0, GL_AMBIENT, baseLightAmb);
		glLightfv(GL_LIGHT0, GL_DIFFUSE, baseLightDiff);
		glLightfv(GL_LIGHT0, GL_SPECULAR, baseLightSpec);
		glEnable(GL_LIGHT0);
		glEnable(GL_LIGHTING);

	}

	//The scene has now been set for base scene rendering...
}

/*
 * Function used for basic haptic drawing...set all HL variables here (most objects will have own
 * parameters), once beginShape is called the scene should be rendered in the same way that was done
 * in the shadowedScene(GL version)...including all extension calls for multi-texturing (if done)
 *
 * Reimplement in a sub-class
 */
void QHapticWidget::paintShadowedHapticScene(){
	if(shadowsEnabled) objScene.drawHaptic();
}

/*
 * Function used for basic haptic drawing...set all HL variables here (most objects will have own
 * parameters), once beginShape is called the scene should be rendered in the same way that was done
 * in the nonShadowedScene(GL version)...make sure only OpenGL 1.1 features are used.
 *
 * Reimplement in a sub-class
 */
void QHapticWidget::paintNonShadowedHapticScene(){
	if(!shadowsEnabled) objScene.drawHaptic();
}

/*
 * Function used in the shadow rendering, perform OpenGL drawing here.
 * If using textures be sure to use multi-texturing, textures should have been initialized to use
 * GL_MODULATE for their env_mode...use the unit starting at 1, 0 is used for the shadow map:
 *		glActiveTextureARB(GL_TEXTURE1_ARB);
 *		glBindTexture(GL_TEXTURE_2D, <texture_id>);
 *		glEnable(GL_TEXTURE_2D);
 * 
 * Extend this for shadow support...currently back faces are used for shadow projection to avoid flicker
 * based on this fact, the drawing that is done should be of closed objects
 * Trajectory is NOT drawn by default
 */
void QHapticWidget::paintShadowedScene(int pass){
	//Draw Object Scene
	objScene.drawGraphic(pass==1);

	//Draw Cursor in this function if shadows are enabled, otherwise draw it in the NonShadowed function
	glPushMatrix();
		objScene.applyPObjectTransform();
		drawCursor(); //Drawing cursor	
	glPopMatrix();
}

/*
 * Function used for basic drawing...textures, lighting, and all basic features of GL 1.1 are
 * what are called for here. Place code for non-shadowed scenes here, if shadows are disabled
 * this is the function that is called. Also this function provides the ability to draw objects that
 * shouldn't be shadowed...i.e. Scene maps (textured plane representing the distance...env map) 
 * Trajectory is NOT drawn by default
 */
void QHapticWidget::paintNonShadowedScene(){
	//Draw Cursor in this function if shadows are not enabled, otherwise draw it in the shadowed function
	if(!shadowsEnabled){
		//Draw Object Scene
		objScene.drawGraphic(true);

		glPushMatrix();
			objScene.applyPObjectTransform();
			drawCursor(); //Drawing cursor	
		glPopMatrix();
	}
}

/*
 * Function used to create the display lists and load the models to be used
 * Make sure to test support for models before using them: if(modelingEnabled){<code>}
 * 
 * Only cursor implemented at the moment
 * This should be reimplemented for all interactive/complex objects.
 */
void QHapticWidget::createDisplayListsModels(){
	GLUquadricObj *qobj = 0;

	gCursorDisplayList = glGenLists(1);
    glNewList(gCursorDisplayList, GL_COMPILE);
    qobj = gluNewQuadric();
           
    gluCylinder(qobj, 0.0, 0.5, 1.5,
                        15, 15);
	//Translate so tip is at origin
    glTranslated(0.0, 0.0, 1.5);
    gluCylinder(qobj, 0.5, 0.0, 1.5 / 5.0,
                15, 15);
    gluDeleteQuadric(qobj);
    glEndList();
}

/*
 * Function to draw the cursor, should reimplement if color should be changed or
 * Other effects need to be done to it.
 */
void QHapticWidget::drawCursor(){

    glPushAttrib(GL_CURRENT_BIT | GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glPushMatrix();	
    
	if(useHapticRenderHL){ //Use the current camera view....
		// Apply the workspace view transform. 
		HLdouble proxyxform[16];  
		//hduVector3Dd pos;
		// Get the proxy transform in world coordinates.
		hlGetDoublev(HL_PROXY_TRANSFORM, proxyxform);
		//hlGetDoublev(HL_PROXY_POSITION, pos);
		glMultMatrixd(proxyxform);
		//glMultMatrixd(hduMatrix::createTranslation(pos));
		
		// Apply the local cursor scale factor. 
		glScaled(gCursorScale, gCursorScale, gCursorScale);

	} else { //Use the camera view transformation that was gathered upon initialization

		glMultMatrixd(hapticToGraphicTransform);
		glMultMatrixd(state.transform);
		glTranslated(tipOffset[0],tipOffset[1],tipOffset[2]);

		// Apply the local cursor scale factor. Needs to be increased when using this transformation
		glScaled(15*gCursorScale, 15*gCursorScale, 15*gCursorScale);
	}
    
    glEnable(GL_COLOR_MATERIAL);
    glColor3f(0.0, 0.5, 1.0);

    glCallList(gCursorDisplayList);

    glPopMatrix(); 
    glPopAttrib();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
//	UTILITY FUNCTIONS
//
////////////////////////////////////////////////////////////////////////////////////////////////////////////

/*
 * Function that applies the rotation matrix to the hl matrix mode that has context
 */
void QHapticWidget::hapticFeelFrom (HLdouble handx, HLdouble handy, HLdouble handz, 
                  HLdouble centerx, HLdouble centery, HLdouble centerz,
                  HLdouble upx, HLdouble upy, HLdouble upz)
{
	// create vectors for rotation
	hduVector3Dd F(centerx-handx, centery-handy, centerz-handz);
	hduVector3Dd U(upx,upy,upz);
	F.normalize();
	U.normalize();
	hduVector3Dd s = F.crossProduct(U);
	hduVector3Dd u = s.crossProduct(F);

	hduMatrix mat(s[0], s[1], s[2], 0.0,
				  u[0], u[1], u[2], 0.0,
				  -F[0], -F[1], -F[2], 0.0,
				  0.0,  0.0,  0.0,  1.0);		

	// move hand to origin
	hlMultMatrixd(mat);
	hlTranslated(-handx, -handy, -handz);		
}

/*
 * Function that loads an image file (BMP), and uses GL to initialize the texture memory usage, creates mipmaps for it,
 * and returns the assigned texture ID.
 * 
 * function is not declared virtual as it supplies the basic ability to load a bitmap image, functions that provide more functionality
 * should be written as entirely new functions (load generic image would be a place to expand upon).
 * NOTE: This is dependant on Windows specific functions
 */
int QHapticWidget::loadBitmap(char *filename) 
{
    int i, j=0;
    FILE *l_file; 
    unsigned char *l_texture; //The pointer to the memory zone in which we will load the texture
     
    // windows.h gives us these types to work with the Bitmap files
	// MODIFY: Will need to change this code when porting to MAC or LINUX
    BITMAPFILEHEADER fileheader; 
    BITMAPINFOHEADER infoheader;
    RGBTRIPLE rgb;

	// Let GL give us the texture ID
    GLuint texID;
	glGenTextures(1, &texID);

	// Open the file for reading
    if( (l_file = fopen(filename, "rb"))==NULL) return (-1); 
    
    fread(&fileheader, sizeof(fileheader), 1, l_file); // Read the fileheader
    
    fseek(l_file, sizeof(fileheader), SEEK_SET); // Jump the fileheader
    fread(&infoheader, sizeof(infoheader), 1, l_file); // and read the infoheader

    // Now we need to allocate the memory for our image (width * height * color deep)
    l_texture = (byte *) malloc(infoheader.biWidth * infoheader.biHeight * 4);
    // And fill it with zeros
    memset(l_texture, 0, infoheader.biWidth * infoheader.biHeight * 4);
 
    // At this point we can read every pixel of the image
    for (i=0; i < infoheader.biWidth*infoheader.biHeight; i++)
    {            
            // We load an RGB value from the file
            fread(&rgb, sizeof(rgb), 1, l_file); 

            // And store it
            l_texture[j+0] = rgb.rgbtRed; // Red component
            l_texture[j+1] = rgb.rgbtGreen; // Green component
            l_texture[j+2] = rgb.rgbtBlue; // Blue component
            l_texture[j+3] = 255; // Alpha value
            j += 4; // Go to the next position
    }

    fclose(l_file); // Closes the file stream
    
	//////////////////////////////////////////////////////
	// File loaded time to load it into GL
	//////////////////////////////////////////////////////
	
	// Bind the ID texture
    glBindTexture(GL_TEXTURE_2D, texID); 

    // The next commands sets the texture parameters
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // If the u,v coordinates overflow the range 0,1 the image is repeated
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // The magnification function ("linear" produces better results)
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST); //The minifying function

    // Default the texture to overide any other material/color/texture that is applied to the poly.
	// (Can be modified when texture is reloaded...will need to for shadowing, and multi-texturing)
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE); 

    // Finally we define the 2d texture
    glTexImage2D(GL_TEXTURE_2D, 0, 4, infoheader.biWidth, infoheader.biHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, l_texture);

    // And create 2d mipmaps for the minifying function
    gluBuild2DMipmaps(GL_TEXTURE_2D, 4, infoheader.biWidth, infoheader.biHeight, GL_RGBA, GL_UNSIGNED_BYTE, l_texture);

    free(l_texture); // Free the memory we used to load the texture

    return texID; // Returns the current texture OpenGL ID
}

/*
 * Utility function for performing matrix multiplication for two 4x4 matrices (mat1 and mat2)
 * the resultant values are placed into the supplied matrix, some optimizations are included
 */
void QHapticWidget::multiplyMatrix4x4(GLfloat* mat1, GLfloat *mat2, GLfloat *result){
	//Optimise for matrices in which bottom row is (0, 0, 0, 1) in both matrices
	if(	mat1[3]==0.0f && mat1[7]==0.0f && mat1[11]==0.0f && mat1[15]==1.0f	&&
		mat2[3]==0.0f && mat2[7]==0.0f &&
		mat2[11]==0.0f && mat2[15]==1.0f)
	{
		result[0] = mat1[0]*mat2[0]+mat1[4]*mat2[1]+mat1[8]*mat2[2];
		result[1] = mat1[1]*mat2[0]+mat1[5]*mat2[1]+mat1[9]*mat2[2];
		result[2] = mat1[2]*mat2[0]+mat1[6]*mat2[1]+mat1[10]*mat2[2];
		result[3] = 0.0f;
		result[4] = mat1[0]*mat2[4]+mat1[4]*mat2[5]+mat1[8]*mat2[6];
		result[5] = mat1[1]*mat2[4]+mat1[5]*mat2[5]+mat1[9]*mat2[6];
		result[6] = mat1[2]*mat2[4]+mat1[6]*mat2[5]+mat1[10]*mat2[6];
		result[7] = 0.0f;
		result[8] = mat1[0]*mat2[8]+mat1[4]*mat2[9]+mat1[8]*mat2[10];
		result[9] = mat1[1]*mat2[8]+mat1[5]*mat2[9]+mat1[9]*mat2[10];
		result[10] = mat1[2]*mat2[8]+mat1[6]*mat2[9]+mat1[10]*mat2[10];
		result[11] = 0.0f;
		result[12] = mat1[0]*mat2[12]+mat1[4]*mat2[13]+mat1[8]*mat2[14]+mat1[12];
		result[13] = mat1[1]*mat2[12]+mat1[5]*mat2[13]+mat1[9]*mat2[14]+mat1[13];
		result[14] = mat1[2]*mat2[12]+mat1[6]*mat2[13]+mat1[10]*mat2[14]+mat1[14];
		result[15] = 1.0f;
	}

	//Optimise for when bottom row of 1st matrix is (0, 0, 0, 1)
	else if(	mat1[3]==0.0f && mat1[7]==0.0f && mat1[11]==0.0f && mat1[15]==1.0f)
	{
		result[0] = mat1[0]*mat2[0]+mat1[4]*mat2[1]+mat1[8]*mat2[2]+mat1[12]*mat2[3];
		result[1] = mat1[1]*mat2[0]+mat1[5]*mat2[1]+mat1[9]*mat2[2]+mat1[13]*mat2[3];
		result[2] = mat1[2]*mat2[0]+mat1[6]*mat2[1]+mat1[10]*mat2[2]+mat1[14]*mat2[3];
		result[3] = mat2[3];
		result[4] = mat1[0]*mat2[4]+mat1[4]*mat2[5]+mat1[8]*mat2[6]+mat1[12]*mat2[7];
		result[5] = mat1[1]*mat2[4]+mat1[5]*mat2[5]+mat1[9]*mat2[6]+mat1[13]*mat2[7];
		result[6] = mat1[2]*mat2[4]+mat1[6]*mat2[5]+mat1[10]*mat2[6]+mat1[14]*mat2[7];
		result[7] = mat2[7];
		result[8] = mat1[0]*mat2[8]+mat1[4]*mat2[9]+mat1[8]*mat2[10]+mat1[12]*mat2[11];
		result[9] = mat1[1]*mat2[8]+mat1[5]*mat2[9]+mat1[9]*mat2[10]+mat1[13]*mat2[11];
		result[10] = mat1[2]*mat2[8]+mat1[6]*mat2[9]+mat1[10]*mat2[10]+mat1[14]*mat2[11];
		result[11] = mat2[11];
		result[12] = mat1[0]*mat2[12]+mat1[4]*mat2[13]+mat1[8]*mat2[14]+mat1[12]*mat2[15];
		result[13] = mat1[1]*mat2[12]+mat1[5]*mat2[13]+mat1[9]*mat2[14]+mat1[13]*mat2[15];
		result[14] = mat1[2]*mat2[12]+mat1[6]*mat2[13]+mat1[10]*mat2[14]+mat1[14]*mat2[15];
		result[15] = mat2[15];
	}

	//Optimise for when bottom row of 2nd matrix is (0, 0, 0, 1)
	else if(	mat2[3]==0.0f && mat2[7]==0.0f &&
		mat2[11]==0.0f && mat2[15]==1.0f)
	{
		result[0] = mat1[0]*mat2[0]+mat1[4]*mat2[1]+mat1[8]*mat2[2];
		result[1] = mat1[1]*mat2[0]+mat1[5]*mat2[1]+mat1[9]*mat2[2];
		result[2] = mat1[2]*mat2[0]+mat1[6]*mat2[1]+mat1[10]*mat2[2];
		result[3] = mat1[3]*mat2[0]+mat1[7]*mat2[1]+mat1[11]*mat2[2];
		result[4] = mat1[0]*mat2[4]+mat1[4]*mat2[5]+mat1[8]*mat2[6];
		result[5] = mat1[1]*mat2[4]+mat1[5]*mat2[5]+mat1[9]*mat2[6];
		result[6] = mat1[2]*mat2[4]+mat1[6]*mat2[5]+mat1[10]*mat2[6];
		result[7] = mat1[3]*mat2[4]+mat1[7]*mat2[5]+mat1[11]*mat2[6];
		result[8] = mat1[0]*mat2[8]+mat1[4]*mat2[9]+mat1[8]*mat2[10];
		result[9] = mat1[1]*mat2[8]+mat1[5]*mat2[9]+mat1[9]*mat2[10];
		result[10] = mat1[2]*mat2[8]+mat1[6]*mat2[9]+mat1[10]*mat2[10];
		result[11] = mat1[3]*mat2[8]+mat1[7]*mat2[9]+mat1[11]*mat2[10];
		result[12] = mat1[0]*mat2[12]+mat1[4]*mat2[13]+mat1[8]*mat2[14]+mat1[12];
		result[13] = mat1[1]*mat2[12]+mat1[5]*mat2[13]+mat1[9]*mat2[14]+mat1[13];
		result[14] = mat1[2]*mat2[12]+mat1[6]*mat2[13]+mat1[10]*mat2[14]+mat1[14];
		result[15] = mat1[3]*mat2[12]+mat1[7]*mat2[13]+mat1[11]*mat2[14]+mat1[15];
	} else {	
	
		result[0] = mat1[0]*mat2[0]+mat1[4]*mat2[1]+mat1[8]*mat2[2]+mat1[12]*mat2[3];
		result[1] = mat1[1]*mat2[0]+mat1[5]*mat2[1]+mat1[9]*mat2[2]+mat1[13]*mat2[3];
		result[2] = mat1[2]*mat2[0]+mat1[6]*mat2[1]+mat1[10]*mat2[2]+mat1[14]*mat2[3];
		result[3] = mat1[3]*mat2[0]+mat1[7]*mat2[1]+mat1[11]*mat2[2]+mat1[15]*mat2[3];
		result[4] = mat1[0]*mat2[4]+mat1[4]*mat2[5]+mat1[8]*mat2[6]+mat1[12]*mat2[7];
		result[5] = mat1[1]*mat2[4]+mat1[5]*mat2[5]+mat1[9]*mat2[6]+mat1[13]*mat2[7];
		result[6] = mat1[2]*mat2[4]+mat1[6]*mat2[5]+mat1[10]*mat2[6]+mat1[14]*mat2[7];
		result[7] = mat1[3]*mat2[4]+mat1[7]*mat2[5]+mat1[11]*mat2[6]+mat1[15]*mat2[7];
		result[8] = mat1[0]*mat2[8]+mat1[4]*mat2[9]+mat1[8]*mat2[10]+mat1[12]*mat2[11];
		result[9] = mat1[1]*mat2[8]+mat1[5]*mat2[9]+mat1[9]*mat2[10]+mat1[13]*mat2[11];
		result[10] = mat1[2]*mat2[8]+mat1[6]*mat2[9]+mat1[10]*mat2[10]+mat1[14]*mat2[11];
		result[11] = mat1[3]*mat2[8]+mat1[7]*mat2[9]+mat1[11]*mat2[10]+mat1[15]*mat2[11];
		result[12] = mat1[0]*mat2[12]+mat1[4]*mat2[13]+mat1[8]*mat2[14]+mat1[12]*mat2[15];
		result[13] = mat1[1]*mat2[12]+mat1[5]*mat2[13]+mat1[9]*mat2[14]+mat1[13]*mat2[15];
		result[14] = mat1[2]*mat2[12]+mat1[6]*mat2[13]+mat1[10]*mat2[14]+mat1[14]*mat2[15];
		result[15] = mat1[3]*mat2[12]+mat1[7]*mat2[13]+mat1[11]*mat2[14]+mat1[15]*mat2[15];
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
//	PROPERTY/ATTRIBUTE FUNCTIONS
//
////////////////////////////////////////////////////////////////////////////////////////////////////////////

/*
 * Enables/Disables shadowing based upon the boolean varibale passed
 * true - shadowing is activated...dependant on whether or not it is available, this will reset the 
 *		  the camera, and light projection/viewport matrices
 * false - shadowing is turned off
 */
void QHapticWidget::turnShadowsOnOff(bool toBeOn){
	if(toBeOn && shadowsAvailable){
		//First set up the matricies to avoid it being activated without the matrices set up
		//NOTE: multiple threads are running
		shadowsEnabled=true;
	}
	else
		shadowsEnabled=false;
	emit shadowsChanged(shadowsEnabled);
}

/*
 * Enables/Disables modeling based upon the boolean varibale passed
 * true - modeling is activated...dependant on whether or not it is available
 * false - modeling is turned off
 */
void QHapticWidget::turnModelingOnOff(bool toBeOn){
	if(toBeOn && modelingAvailable)
		modelingEnabled=true; //no other overhead is needed for modeling to be turned on
	else
		modelingEnabled=false;
	emit modelingChanged(modelingEnabled);
}

/*
 * Sets the shadow maps size, will reject (i.e. not change it) if not a power of 2
 */ 
void QHapticWidget::changeShadowMapSize(int size){
	if((size!=0) && (size&(size-1))==0){
		shadowMapSize = size;
		glBindTexture(GL_TEXTURE_2D, shadowMapTexID);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		//Enable shadow comparison
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_R_TO_TEXTURE);
		//Shadow comparison should be true (ie not in shadow) if r<=texture
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
		//Shadow comparison should generate an INTENSITY result
		glTexParameteri(GL_TEXTURE_2D, GL_DEPTH_TEXTURE_MODE, GL_INTENSITY);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowMapSize, shadowMapSize, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, NULL);
		glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE, GL_MODULATE);
		emit shadowSizeChanged(size);
	}
}

/*
 * Sets the Cursor's size (Can make larger for those who have difficulty seeing it). Will not allow it to be set to zero
 */
void QHapticWidget::changeCursorScalingFactor(double factor){
	if(factor!=0){
		gCursorScale = gCursorScale*factor/cursorScalingFactor;
		cursorScalingFactor = factor;
		emit cursorScaleChanged(factor);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////
//
//	SLOTS
//
////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
 * Update protocol for animation or other periodic events that modify GL or Haptic Workspaces
 * (implementing classes must include "updateGL" if GL workspace is modified...e.g. moving boxes)
 * Should be reimplemented in sub-class for animation effects.
 */
void QHapticWidget::updateTick(){
	updateGL();
}

/*
 * Slot for modifying whether or not modeling is used outside the widget
 */
void QHapticWidget::setModeling(bool enable){
	this->turnModelingOnOff(enable);
}

/*
 * Slot for modifying whether or not shadows are used outside the widget
 */
void QHapticWidget::setShadows(bool enable){
	this->turnShadowsOnOff(enable);
}

/*
 * Slot for modifying the cursor's scale (1.0 is default) outside the widget
 */
void QHapticWidget::setCursorScalingFactor(double factor){
	this->changeCursorScalingFactor(factor);
}

/*
 * Slot for modifying the shadow map's resolution outside the widget
 */
void QHapticWidget::setShadowMapSize(int size){
	this->changeShadowMapSize(size);
}

/*
 * Slot for modifying the cursor's color outside the widget
 */
void QHapticWidget::setCursorColor(){
	QColor color = QColorDialog::getColor(QColor::fromRgb((int)(cursorColor[0]*255),(int)(cursorColor[1]*255),(int)(cursorColor[2]*255)), this);
     if (color.isValid()) {
		 cursorColor[0] = color.red()/255.0;
		 cursorColor[1] = color.green()/255.0;
		 cursorColor[2] = color.blue()/255.0;
     }
}

/*
 * Slot for modifying the background color outside the widget
 */
void QHapticWidget::setBackgroundColor(){
	QColor color = QColorDialog::getColor(QColor::fromRgb((int)(backR*255),(int)(backG*255),(int)(backB*255)), this);
     if (color.isValid()) {
		 backR = color.red()/255.0;
		 backG = color.green()/255.0;
		 backB = color.blue()/255.0;
		 glClearColor(backR, backG, backB, 1.0f);
     }
}

/*
 * Slot for modifying the target trajectory's color outside the widget
 */
void QHapticWidget::setTargetTrajColor(){
	double prevColor[3];
	trajScene.getColor(false,prevColor);
	QColor color = QColorDialog::getColor(QColor::fromRgb((int)(prevColor[0]*255),(int)(prevColor[1]*255),(int)(prevColor[2]*255)), this);
     if (color.isValid()) {
		 trajScene.changeColor(false, color.red()/255.0,color.green()/255.0,color.blue()/255.0);
     }
}

/*
 * Slot for modifying the current trajectory's color outside the widget
 */
void QHapticWidget::setTrajIndicatorColor(){
	double prevColor[3];
	trajScene.getIndicatorColor(prevColor);
	QColor color = QColorDialog::getColor(QColor::fromRgb((int)(prevColor[0]*255),(int)(prevColor[1]*255),(int)(prevColor[2]*255)), this);
     if (color.isValid()) {
		 trajScene.changeIndicatorColor(color.red()/255.0,color.green()/255.0,color.blue()/255.0);
     }
}

/*
 * Slot for modifying the current trajectory's color outside the widget
 */
void QHapticWidget::setCurrentTrajColor(){
	double prevColor[3];
	trajScene.getColor(true,prevColor);
	QColor color = QColorDialog::getColor(QColor::fromRgb((int)(prevColor[0]*255),(int)(prevColor[1]*255),(int)(prevColor[2]*255)), this);
     if (color.isValid()) {
		 trajScene.changeColor(true, color.red()/255.0,color.green()/255.0,color.blue()/255.0);
     }
}

void QHapticWidget::setTargetTrajWidth(double width){
	trajScene.changeWidth(false,width);
}

void QHapticWidget::setCurrentTrajWidth(double width){
	trajScene.changeWidth(true,width);
}

void QHapticWidget::setTargetTrajMagBasedOnOff(bool isOn){
	trajScene.changeMagBased(false,isOn);
}

void QHapticWidget::setCurrentTrajMagBasedOnOff(bool isOn){
	trajScene.changeMagBased(true,isOn);
}

void QHapticWidget::setTargetTrajVisibilityOnOff(bool isOn){
	trajScene.changeVisibility(false,isOn);
}

void QHapticWidget::setCurrentTrajVisibilityOnOff(bool isOn){
	trajScene.changeVisibility(true,isOn);
}

void QHapticWidget::setIndicatorScale(double scale){
	trajScene.changeIndicatorScaleFactor(scale);
}

void QHapticWidget::toggleIndicatorVisibility(bool isOn){
	trajScene.turnOnOffStartIndicator(isOn);
}

void QHapticWidget::browseForIndicatorLoadFile(){
	QString fileName = QFileDialog::getOpenFileName(this,"Model File",startIndicatorLoadPath,"Model Files (*.obj)");
	if (!fileName.isEmpty())
         emit indicatorLoadTextChange(fileName);
}

void QHapticWidget::browseForTargetLoadFile(){
	QString fileName = QFileDialog::getOpenFileName(this,"Target Trajectory File",targetTrajLoadPath,"Trajectory Files (*.dat)");
	if (!fileName.isEmpty())
         emit targetFileLoadTextChange(fileName);
}

void QHapticWidget::browseForTargetSaveFile(){
	QString fileName = QFileDialog::getOpenFileName(this,"Target Trajectory File",targetTrajSavePath,"Trajectory Files (*.dat)");
	if (!fileName.isEmpty())
         emit targetFileSaveTextChange(fileName);
}

void QHapticWidget::browseForAccuracySaveFile(){
	QString fileName = QFileDialog::getOpenFileName(this,"Accuracy Trajectory File",targetTrajSavePath,"Trajectory Files (*.dat)");
	if (!fileName.isEmpty())
         emit accuracyFileSaveTextChange(fileName);
}

void QHapticWidget::updateAccuracySavePath(QString s){
	accuracyTrajSavePath = s;
}
void QHapticWidget::updateIndicatorLoadPath(QString s){
	startIndicatorLoadPath = s;
}
void QHapticWidget::saveNewAccuracy(){
	trajScene.writePrevPathsData(accuracyTrajSavePath.toAscii().data());
	emit postAccuracy("Checked Paths Saved!");
}

void QHapticWidget::updateTargetSavePath(QString s){
	targetTrajSavePath = s;
}
void QHapticWidget::saveNewTarget(){
	trajScene.writeCapturedData(targetTrajSavePath.toAscii().data());
}
void QHapticWidget::updateTargetLoadPath(QString s){
	targetTrajLoadPath = s;
}
void QHapticWidget::loadTarget(){
	trajScene.loadTargetTraj(targetTrajLoadPath.toAscii().data());
}
void QHapticWidget::loadIndicatorObj(){
	if(startIndicatorLoadPath=="<Default>") trajScene.changeIndicatorObject();
	trajScene.changeIndicatorObject(startIndicatorLoadPath.toAscii().data());
}
void QHapticWidget::clearCurrentTraj(){
	trajScene.clearPlotTraj();
}

void QHapticWidget::setGuidanceMode(bool isOn){
	trajScene.setFreeformOrGuidance(!isOn);
}

void QHapticWidget::setTrainingOrCollection(bool isOn){
	trajScene.setTrainOrCollect(isOn);
}

void QHapticWidget::toggleAutoAcc(bool isOn){
	trajScene.setAccMode(isOn);
}

void QHapticWidget::calcAccuracy(){
	double val = trajScene.calcAccuracy()*100;
	int pass = trajScene.getPassNum();
	trajScene.pushback_CurrentTraj();
	int passCheck = trajScene.getPassNum();
	if(pass!=passCheck)
		emit postAccuracy("Pass #"+QString::number(pass)+": "+QString::number(val,'g',2)+"%");
	else
		emit postAccuracy("Checking same trajectory");
}

void QHapticWidget::emptyPasses(){
	trajScene.clearPrevTraj();
}