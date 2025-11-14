#include <Gl/glew.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <fstream>
#include <string>
#include <sstream>


static void GLClearError() {
	while (glGetError() != GL_NO_ERROR);

}

static bool GLLogCall() {
	while (GLenum error = glGetError()) {
		std::cout << "ERROR: " << error << std::endl;
		return false;
	}
	return true;
}

struct ShaderProgramSource {
	std::string vertex_source;
	std::string fragment_source;
};

static ShaderProgramSource ParseShader(const std::string& file) {
	std::ifstream stream(file);
	std::string line;
	enum class ShaderType {
		None = -1, VERTEX = 0, FRAGMENT = 1
	};


	std::stringstream ss[2];
	ShaderType type = ShaderType::None;
	while (getline(stream, line))
		if (line.find("#shader") != std::string::npos) {
			if (line.find("vertex") != std::string::npos) {
				type = ShaderType::VERTEX;
			}
			else if (line.find("fragment") != std::string::npos) {
				type = ShaderType::FRAGMENT;
			}
		}
		else {
			ss[(int)type] << line << '\n';
		}
	return { ss[0].str(),ss[1].str() };
}


static unsigned int CompileShader(unsigned int type, const std::string& source) {

	unsigned int id = glCreateShader(type);
	const char* src = source.c_str();
	glShaderSource(id, 1, &src, nullptr);
	glCompileShader(id);

	int result;
	glGetShaderiv(id, GL_COMPILE_STATUS, &result);
	if (result == GL_FALSE) {
		int length;
		glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
		char* message = (char*)alloca(length * sizeof(char));
		glGetShaderInfoLog(id, length, &length, message);
		std::cout << "Failed to compile " << (type == GL_VERTEX_SHADER ? " vertex " : " fragment ") << "shader!" << std::endl;
		std::cout << message << std::endl;
		glDeleteShader(id);
		return 0;
	}

	return id;
}

static unsigned int CreateShader(const std::string& vertex_shader, const std::string& fragment_shader) {
	unsigned int program = glCreateProgram();
	unsigned int vs = CompileShader(GL_VERTEX_SHADER, vertex_shader);
	unsigned int fs = CompileShader(GL_FRAGMENT_SHADER, fragment_shader);

	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);
	glValidateProgram(program);

	glDeleteShader(vs);
	glDeleteShader(fs);

	return program;
}

int main(void)
{
	GLFWwindow* window;

	/* Initialize the library */
	if (!glfwInit())
		return -1;

	/* Create a windowed mode window and its OpenGL context */
	window = glfwCreateWindow(640, 480, "Hello World", NULL, NULL);
	if (!window)
	{
		glfwTerminate();
		return -1;
	}
	/* Make the window's context current */
	glfwMakeContextCurrent(window);

	glfwSwapInterval(1);

	// after the current window.
	if (glewInit() != GLEW_OK) {
		std::cout << "Error! " << std::endl;
	}

	float positions[] = {
	   -0.5f,-0.5f,
		0.5f, -0.5f,
		0.5f, 0.5f,
		-0.5f, 0.5f
	};

	unsigned int indices[] = {
		0,1,2,
		2,3,0
	};

	// where the id is going to be stored.
	unsigned int buffer;
	// It gives the unsigned int an id.
	glGenBuffers(1, &buffer);
	// select the buffer. params (what we want to use, the id of the buffer)
	glBindBuffer(GL_ARRAY_BUFFER, buffer);
	// Open GL now has the data which is an array, size 6*4, the actual data, static/dynamic.
	glBufferData(GL_ARRAY_BUFFER, 4 * 2 * sizeof(float), positions, GL_STATIC_DRAW);


	// where the id is going to be stored.
	unsigned int ibo;
	// It gives the unsigned int an id.
	glGenBuffers(1, &ibo);
	// select the buffer. params (what we want to use, the id of the buffer)
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	// Open GL now has the data which is an array, size 6*4, the actual data, static/dynamic.
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, 6 * sizeof(unsigned int), indices, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, 0);
	// To unbind buffer
	// glBindBuffer(GL_ARRAY_BUFFER, 0);

	ShaderProgramSource source = ParseShader("res/shaders/Basic.glsl");

	std::cout << source.fragment_source << "\n" << source.vertex_source;

	unsigned int shader = CreateShader(source.vertex_source, source.fragment_source);
	glUseProgram(shader);

	int location = glGetUniformLocation(shader, "u_color");
	_ASSERT(location != -1);
	glUniform4f(location, 0.8f, 0.3f, 0.8f, 1.0f);

	glUseProgram(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	float r = 0.0f;
	float increment = 0.05f;
	/* Loop until the user closes the window */
	while (!glfwWindowShouldClose(window))
	{
		/* Render here */
		glClear(GL_COLOR_BUFFER_BIT);

		glUseProgram(shader);
		glUniform4f(location, r, 0.3f, 0.8f, 1.0f);

		glBindBuffer(GL_ARRAY_BUFFER, buffer);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 2, 0);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

		if (r > 1.0f) {
			increment = -0.05f;
		}
		else if (r < 0.0f) {
			increment = 0.05f;
		}
		r += increment;

		// draws the binded buffer.
		// glDrawArrays(GL_TRIANGLES, 0, 6); // doesn't need index buffer
		// glDrawElements(GL_TRIANGLES, 3, unsinged int, nullptr); // needs an index buffer.

		/* Swap front and back buffers */
		glfwSwapBuffers(window);

		/* Poll for and process events */
		glfwPollEvents();
	}

	glDeleteProgram(shader);
	glfwTerminate();
	return 0;
}