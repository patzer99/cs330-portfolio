///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Bobby Smith - SNHU Student / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Oct. 19st, 2025
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

// global texture storage
GLuint textureIDs[16];
int loadedTextures = 0;

// helper function to load a texture
bool LoadGLTexture(const char* filename)
{
	int width, height, nrChannels;
	unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);
	if (!data)
	{
		std::cout << "Failed to load texture: " << filename << std::endl;
		return false;
	}

	glGenTextures(1, &textureIDs[loadedTextures]);
	glBindTexture(GL_TEXTURE_2D, textureIDs[loadedTextures]);

	// texture wrapping / filtering
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	// load image based on color channels
	GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
	glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
	glGenerateMipmap(GL_TEXTURE_2D);

	stbi_image_free(data);
	loadedTextures++;
	return true;
}


/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	// matrix math for calculating the final model matrix
	modelView = translation * rotationX * rotationY * rotationZ * scale;

	if (NULL != m_pShaderManager)
	{
		// pass the model matrix into the shader
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		// pass the color values into the shader
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed-in file name into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(const char* textureFile)
{
	if (m_pShaderManager != NULL)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false); // fallback
	}

	
	glBindTexture(GL_TEXTURE_2D, 0); // reset texture binding

	GLuint texture;
	int width, height, nrChannels;
	unsigned char* data = stbi_load(textureFile, &width, &height, &nrChannels, 0);

	if (data)
	{
		GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;

		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);

		// Texture wrapping and filtering options
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// Load the texture data
		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);

		stbi_image_free(data);
	}
	else
	{
		std::cout << "Failed to load texture: " << textureFile << std::endl;
		stbi_image_free(data);
	}

	if (m_pShaderManager != NULL)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true); // ? Tell shader to use texture
	}

}


bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.empty())
		return false;

	for (auto& m : m_objectMaterials)
	{
		if (m.tag == tag)
		{
			material = m;
			return true;
		}
	}
	return false;
}

void SceneManager::SetShaderMaterial(std::string materialTag)
{
	if (m_objectMaterials.empty()) return;

	OBJECT_MATERIAL material;
	if (FindMaterial(materialTag, material))
	{
		m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
		m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
		m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
		m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
		m_pShaderManager->setFloatValue("material.shininess", material.shininess);
	}
}

void SceneManager::DefineObjectMaterials()
{
	// Metallic (for stainless or speaker ring)
	OBJECT_MATERIAL metal;
	metal.tag = "metal";
	metal.ambientColor = glm::vec3(0.6f, 0.6f, 0.6f);
	metal.ambientStrength = 0.3f;
	metal.diffuseColor = glm::vec3(0.8f, 0.8f, 0.9f);
	metal.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);
	metal.shininess = 64.0f;
	m_objectMaterials.push_back(metal);

	// Matte plastic (for wood/paver surfaces)
	OBJECT_MATERIAL matte;
	matte.tag = "matte";
	matte.ambientColor = glm::vec3(0.3f, 0.3f, 0.3f);
	matte.ambientStrength = 0.2f;
	matte.diffuseColor = glm::vec3(0.6f, 0.5f, 0.5f);
	matte.specularColor = glm::vec3(0.2f, 0.2f, 0.2f);
	matte.shininess = 8.0f;
	m_objectMaterials.push_back(matte);
}



/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/
void SceneManager::LoadSceneTextures()
{
	stbi_set_flip_vertically_on_load(true);

	LoadGLTexture("textures/pavers.jpg");        // floor
	LoadGLTexture("textures/stainless.jpg");     // speaker box
	LoadGLTexture("textures/rusticwood.jpg");    // table or background object
	LoadGLTexture("textures/stainedglass.jpg");  // complex highlight texture
	LoadGLTexture("textures/gold-seamless-texture.jpg"); // accent detail

	std::cout << "Loaded " << loadedTextures << " textures successfully." << std::endl;
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is called to add and configure the light
 *  sources for the 3D scene.  There are up to 4 light sources.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// this line of code is NEEDED for telling the shaders to render 
	// the 3D scene with custom lighting - to use the default rendered 
	// lighting then comment out the following line
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	m_pShaderManager->setVec3Value("lightSources[0].position", -3.0f, 4.0f, 6.0f);
	m_pShaderManager->setVec3Value("lightSources[0].ambientColor", 0.01f, 0.01f, 0.01f);
	m_pShaderManager->setVec3Value("lightSources[0].diffuseColor", 0.5f, 0.5f, 0.5f);
	m_pShaderManager->setVec3Value("lightSources[0].specularColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setFloatValue("lightSources[0].focalStrength", 32.0f);
	m_pShaderManager->setFloatValue("lightSources[0].specularIntensity", 0.2f);

	m_pShaderManager->setVec3Value("lightSources[1].position", 3.0f, 4.0f, 6.0f);
	m_pShaderManager->setVec3Value("lightSources[1].ambientColor", 0.01f, 0.01f, 0.01f);
	m_pShaderManager->setVec3Value("lightSources[1].diffuseColor", 0.5f, 0.5f, 0.5f);
	m_pShaderManager->setVec3Value("lightSources[1].specularColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setFloatValue("lightSources[1].focalStrength", 32.0f);
	m_pShaderManager->setFloatValue("lightSources[1].specularIntensity", 0.2f);

	m_pShaderManager->setVec3Value("lightSources[2].position", 0.0f, 3.0f, 20.0f);
	m_pShaderManager->setVec3Value("lightSources[2].ambientColor", 0.2f, 0.2f, 0.2f);
	m_pShaderManager->setVec3Value("lightSources[2].diffuseColor", 0.8f, 0.8f, 0.8f);
	m_pShaderManager->setVec3Value("lightSources[2].specularColor", 0.0f, 0.0f, 0.0f);
	m_pShaderManager->setFloatValue("lightSources[2].focalStrength", 12.0f);
	m_pShaderManager->setFloatValue("lightSources[2].specularIntensity", 0.2f);
}


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	LoadSceneTextures();      // Load all textures into memory first
	DefineObjectMaterials();  // builds matte + metal definitions
	SetupSceneLights();       // Call the lighting setup 
	

	m_basicMeshes->LoadPlaneMesh();     // floor & walls
	m_basicMeshes->LoadBoxMesh();       // speaker bodies, keyboard
	m_basicMeshes->LoadSphereMesh();    // speaker cones
	m_basicMeshes->LoadTorusMesh();     // speaker rings

	
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,  // rotation degree
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	
	// Use texture instead of pure color so the plane reflects light
	SetShaderMaterial("matte");
	SetShaderColor(1, 1, 1, 1);
	SetShaderTexture("textures/pavers.jpg");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 1.0f, 10.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 9.0f, -10.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Use a subtle surface texture instead of white color
	SetShaderMaterial("matte");
	SetShaderColor(1, 1, 1, 1);
	SetShaderTexture("textures/drywall.jpg");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/

	/**********************************************************/
	/*** Speaker body (box) ***********************************/
	/**********************************************************/
	scaleXYZ = glm::vec3(2.0f, 4.0f, 2.0f);   // tall black box
	positionXYZ = glm::vec3(-4.0f, 2.0f, 0.0f); // left side
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("metal");
	SetShaderColor(1, 1, 1, 1);
	SetShaderTexture("textures/stainless.jpg"); // almost black
	m_basicMeshes->DrawBoxMesh();

	/**********************************************************/
	/*** Woofer cone (dark grey) ******************************/
    /**********************************************************/
	scaleXYZ = glm::vec3(1.0f, 1.0f, 0.2f);
	positionXYZ = glm::vec3(-4.0f, 2.0f, 1.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("matte");
	SetShaderColor(1, 1, 1, 1);
	SetShaderTexture("textures/rusticwood.jpg"); // dark grey woofer
	m_basicMeshes->DrawSphereMesh();

	/**********************************************************/
	/*** Dust cap (light grey, center of woofer) **************/
	/**********************************************************/
	scaleXYZ = glm::vec3(0.4f, 0.4f, 0.2f);
	positionXYZ = glm::vec3(-4.0f, 2.0f, 1.2f); // push forward in Z
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("metal");
	SetShaderColor(1, 1, 1, 1);
	SetShaderTexture("textures/drywall.jpg"); // light grey
	m_basicMeshes->DrawSphereMesh();

	/**********************************************************/
	/*** Tweeter (small dark circle near top) *****************/
	/**********************************************************/
	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.2f);
	positionXYZ = glm::vec3(-4.0f, 3.5f, 1.05f); // above woofer
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("matte");
	SetShaderColor(1, 1, 1, 1);
	SetShaderTexture("textures/abstract.jpg"); // very dark grey
	m_basicMeshes->DrawSphereMesh();

	// ====================== RIGHT SPEAKER ======================
	
	scaleXYZ = glm::vec3(2.0f, 4.0f, 2.0f);
	positionXYZ = glm::vec3(4.0f, 2.0f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("metal");
	SetShaderTexture("textures/stainless.jpg");
	m_basicMeshes->DrawBoxMesh();

	scaleXYZ = glm::vec3(1.0f, 1.0f, 0.2f);
	positionXYZ = glm::vec3(4.0f, 2.0f, 1.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("matte");
	SetShaderTexture("textures/rusticwood.jpg");
	m_basicMeshes->DrawSphereMesh();

	scaleXYZ = glm::vec3(0.4f, 0.4f, 0.2f);
	positionXYZ = glm::vec3(4.0f, 2.0f, 1.2f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("metal");
	SetShaderTexture("textures/drywall.jpg");
	m_basicMeshes->DrawSphereMesh();

	scaleXYZ = glm::vec3(0.3f, 0.3f, 0.2f);
	positionXYZ = glm::vec3(4.0f, 3.5f, 1.05f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("matte");
	SetShaderTexture("textures/abstract.jpg");
	m_basicMeshes->DrawSphereMesh();

	// ====================== KEYBOARD (BLACK & WHITE PIANO) ==========================

	// Piano body (black)
	scaleXYZ = glm::vec3(10.0f, 1.0f, 2.0f);
	positionXYZ = glm::vec3(0.0f, 1.0f, 0.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("matte");
	SetShaderColor(0.0f, 0.0f, 0.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	// White key layer
	scaleXYZ = glm::vec3(9.5f, 0.1f, 0.5f);
	positionXYZ = glm::vec3(0.0f, 1.6f, 1.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("metal");
	SetShaderColor(1.0f, 1.0f, 1.0f, 1.0f); 
	m_basicMeshes->DrawBoxMesh();

	// Black keys looped small boxes
	for (float x = -3.5f; x <= 3.5f; x += 1.0f)
	{
		scaleXYZ = glm::vec3(0.2f, 0.15f, 0.5f);
		positionXYZ = glm::vec3(x, 1.7f, 1.1f);
		SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
		SetShaderMaterial("matte");
		SetShaderColor(0.05f, 0.05f, 0.05f, 1.0f); 
		m_basicMeshes->DrawBoxMesh();
	}


	// ====================== BENCH =============================
	// Seat
	scaleXYZ = glm::vec3(3.0f, 0.5f, 1.0f);
	positionXYZ = glm::vec3(0.0f, 0.5f, 3.0f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("matte");
	SetShaderTexture("textures/stainedglass.jpg");
	m_basicMeshes->DrawBoxMesh();

	// Bench legs looped
	for (float x = -1.2f; x <= 1.2f; x += 2.4f)
	{
		for (float z = -0.3f; z <= 0.3f; z += 0.6f)
		{
			scaleXYZ = glm::vec3(0.2f, 1.0f, 0.2f);
			positionXYZ = glm::vec3(x, 0.0f, 3.0f + z);
			SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
			SetShaderMaterial("metal");
			SetShaderTexture("textures/gold-seamless-texture.jpg");
			m_basicMeshes->DrawBoxMesh();
		}
	}

	// ====================== MIRROR ============================
	scaleXYZ = glm::vec3(8.0f, 4.0f, 0.1f);
	positionXYZ = glm::vec3(0.0f, 8.0f, -9.8f);
	SetTransformations(scaleXYZ, 0, 0, 0, positionXYZ);
	SetShaderMaterial("metal");
	SetShaderTexture("textures/stainless.jpg");
	m_basicMeshes->DrawBoxMesh();

	// ====================== END OF SCENE ======================


}

