#ifndef MODEL_RK1808_DECRYPT_H
#define MODEL_RK1808_DECRYPT_H

#include <fstream>
#include <iostream>

using namespace std;

class DECRYPT
{
	public:
		bool encrypt_model(const char *model_path, const char *entrypt_model_path);
		unsigned char* decrypt_model(const char *model_path, int& model_len);

		bool encrypt_label(const char *label_path, const char *entrypt_label_path);
                string decrypt_label(const char *label_path);

};






#endif

