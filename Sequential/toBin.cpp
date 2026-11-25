

#define _CRT_SECURE_NO_WARNINGS

#include <cassert>
#include <fstream>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <map>
#include <cstring>
#include <cstdint>
#include <limits>

using ui = unsigned int;
const ui FILELEN = 1024;

static int fileSuffixPos(char* filepath) {
	int j = strlen(filepath) - 1;
	while (filepath[j] != '.')
		j--;
	return j + 1;
}

static FILE *open_file(const char *file_name, const char *mode) {
	FILE *f = fopen(file_name, mode);
	if (f == nullptr) {
		printf("Can not open file: %s\n", file_name);
		exit(1);
	}

	return f;
}

static std::string integer_to_string(long long number) {
	std::vector<ui> sequence;
	if (number == 0) sequence.push_back(0);
	while (number > 0) {
		sequence.push_back(number % 1000);
		number /= 1000;
	}

	char buf[5];
	std::string res;
	for (unsigned int i = sequence.size(); i > 0; i--) {
		if (i == sequence.size()) sprintf(buf, "%u", sequence[i - 1]);
		else sprintf(buf, ",%03u", sequence[i - 1]);
		res += std::string(buf);
	}
	return res;
}

ui n, m;
ui* pstart;
ui* edges;
ui* reverse;
void readDIMACS2Text(const char* filepath) {
	std::ifstream infile;
	char buf[1024];
	char tmps1[1024], tmps2[1024];
	std::vector<std::pair<ui, ui> > epairs;
	std::vector<ui> nodes;
	infile.open(filepath, std::ios::in);
	if (!infile.is_open()) {
		fprintf(stderr, "can not find file %s\n", filepath);
		exit(1);
	}
	int from, to;
	infile.getline(buf, 1024);

	while (buf[0] != 'p') infile.getline(buf, 1024);
	sscanf(buf, "%s %s %d %d", tmps1, tmps2, &n, &m);
	int lno = 1;
	while (infile.getline(buf, 1024)) {
		if (strlen(buf) == 0) continue;
		if (buf[0] != 'e') {
			fprintf(stderr, "ERROR in line %d\n", lno );
			continue;
		}
		sscanf(buf, "%s %d %d", tmps1, &from, &to);
		if (from != to) {
			epairs.push_back(std::make_pair(from, to));
			epairs.push_back(std::make_pair(to, from));
			nodes.push_back(from);
			nodes.push_back(to);
		}
		lno++;
	}
	sort(nodes.begin(), nodes.end());
	nodes.erase(unique(nodes.begin(), nodes.end()), nodes.end());

	sort(epairs.begin(), epairs.end());
	epairs.erase(unique(epairs.begin(), epairs.end()), epairs.end());

	ui contn = 1;
	std::map<ui, ui> idmp;
	for (ui i = 0; i < nodes.size(); i++) {
		idmp[nodes[i]] = i;
		if (nodes[i] != i) {
			contn = 0;
		}
	}
	if (contn == 0) printf("Node ids are not preserved! \n");

	n = nodes.size();
	m = epairs.size();
	printf("n = %s, (undirected) m = %s\n",
		integer_to_string(n).c_str(),
		integer_to_string(m / 2).c_str());

	pstart = new ui[n + 1];
	edges = new ui[m];
	reverse = new ui[m];
	ui j = 0;
	for (ui i = 0; i < n; i++) {
		pstart[i] = j;
		while (j < m && epairs[j].first == nodes[i]) {
			edges[j] = idmp[epairs[j].second];
			reverse[j] = i;
			++j;
		}
		std::sort(edges + pstart[i], edges + j);
	}
	pstart[n] = j;
}

void readRawSNAPText(const char* filepath) {
	std::ifstream infile;
	std::string line;

	using OriginalId = std::uint64_t;
	std::vector<std::pair<OriginalId, OriginalId> > epairs;
	std::vector<OriginalId> nodes;

	infile.open(filepath, std::ios::in);
	if (!infile.is_open()) {
		fprintf(stderr, "can not find file %s\n", filepath);
		exit(1);
	}
	std::uint64_t temp1=0, line_number=0;
	const auto parse_id = [](const std::string &token, OriginalId &value) {
		if (token.empty()) return false;
		value = 0;
		for (const char ch : token) {
			if (ch < '0' || ch > '9') return false;
			const unsigned digit = static_cast<unsigned>(ch - '0');
			if (value > (std::numeric_limits<OriginalId>::max() - digit) / 10)
				return false;
			value = value * 10 + digit;
		}
		return true;
	};
	while (std::getline(infile, line)) {
		++line_number;
		const auto first = line.find_first_not_of(" \t\r\n");
		if (first == std::string::npos || line[first] == '#') continue;
		std::stringstream ss(line);
		std::string from_token, to_token;
		OriginalId from, to;
		if (!(ss >> from_token >> to_token) ||
			!parse_id(from_token, from) || !parse_id(to_token, to)) {
			fprintf(stderr, "Invalid nonnegative vertex IDs in %s at line %llu\n",
				filepath, static_cast<unsigned long long>(line_number));
			exit(1);
		}
		if (from != to) {
			epairs.push_back(std::make_pair(from, to));
			epairs.push_back(std::make_pair(to, from));
			nodes.push_back(from);
			nodes.push_back(to);
		}
		temp1++;
	}
	if (infile.bad()) {
		fprintf(stderr, "Read error in %s\n", filepath);
		exit(1);
	}
	printf("original graph edges:%llu\n", static_cast<unsigned long long>(temp1));
	infile.close();

	sort(nodes.begin(), nodes.end());
	nodes.erase(unique(nodes.begin(), nodes.end()), nodes.end());

	sort(epairs.begin(), epairs.end());
	epairs.erase(unique(epairs.begin(), epairs.end()), epairs.end());

	ui contn = 1;
	if (nodes.size() > std::numeric_limits<ui>::max() ||
		epairs.size() > std::numeric_limits<ui>::max()) {
		fprintf(stderr, "Graph exceeds uint32 binary-format capacity\n");
		exit(1);
	}
	std::map<OriginalId, ui> idmp;
	for (ui i = 0; i < nodes.size(); i++) {
		idmp[nodes[i]] = i;
		if (nodes[i] != i) {
			contn = 0;
		}
	}
	if (contn == 0) printf("Node ids are not preserved! \n");

	n = nodes.size();
	m = epairs.size();
	printf("n = %s, (undirected) m = %s\n",
		integer_to_string(n).c_str(),
		integer_to_string(m / 2).c_str());

	pstart = new ui[n + 1];
	edges = new ui[m];
	reverse = new ui[m];
	ui j = 0;
	for (ui i = 0; i < n; i++) {
		pstart[i] = j;
		while (j < m && epairs[j].first == nodes[i]) {
			edges[j] = idmp[epairs[j].second];
			reverse[j] = i;
			++j;
		}
	}
	pstart[n] = j;
}

int readRawDIM10Text(const char* filepath) {
	std::ifstream infile;
	const int SZBUF = 99999999;
	char *buf = new char[SZBUF];
	std::vector<std::pair<ui, ui> > epairs;
	std::vector<ui> nodes;

	infile.open(filepath, std::ios::in);
	if (!infile.is_open()) {
		fprintf(stderr, "can not find file %s\n", filepath);
		exit(1);
	}

	infile.getline(buf, SZBUF);
	while (buf[0] == '%') infile.getline(buf, SZBUF);

	std::stringstream ss(buf);
	int fmt = 0;
	ss >> n >> m >> fmt;
	if (fmt != 0){
		printf("Format of %s is not supported yet\n", filepath);
		exit(0);
	}
	m *= 2;
	pstart = new ui[n + 1];
	edges = new ui[m];
	reverse = new ui[m];
	ui j = 0;
	for (ui u = 0; u < n; u++) {
		pstart[u] = j;
		infile.getline(buf, SZBUF);
		std::stringstream ss(buf);
		int nei;
		while (ss >> nei) {

			if ((nei - 1) != u) {
				edges[j] = nei - 1;
				reverse[j] = u;
				j++;

			}
		}

		std::sort(edges + pstart[u], edges + j);
	}
	pstart[n] = j;
	assert(j == m);
	printf("n:%d m:%d\n",n,m/2);
	return 0;
}

int writeBinaryGraph(const char* filepath) {
	FILE *f = open_file(filepath, "wb");
	ui tt = sizeof(ui);

	fwrite(&n, sizeof(ui), 1, f);
	fwrite(&m, sizeof(ui), 1, f);
	ui *degree = new ui[n];
	for (ui i = 0; i < n; i++)
		degree[i] = pstart[i + 1] - pstart[i];
	fwrite(degree, sizeof(ui), n, f);
	fwrite(edges, sizeof(ui), m, f);
	fclose(f);
	return 0;
}

void promot() {
	printf("text2bin textfile [binfile]\n");
}

int main(int argc, char** argv) {
	char txtFilePath[FILELEN] = "\0";
	char binFilePath[FILELEN] = "\0";
	if (argc < 2) {
		promot();
		exit(1);;
	}
	else if (argc == 2) {
		strncpy(txtFilePath, argv[1], FILELEN);
	}
	else if (argc == 3) {
		strncpy(txtFilePath, argv[1], FILELEN);
		strncpy(binFilePath, argv[2], FILELEN);
	}
	else {
		printf("Redundant args!\n");
	}

	int pos = fileSuffixPos(txtFilePath);
	if (strcmp(txtFilePath + pos, "graph") == 0) {
		readRawDIM10Text(txtFilePath);
	}
	else if (strcmp(txtFilePath + pos, "txt") == 0) {
		readRawSNAPText(txtFilePath);
	}
	else if (strcmp(txtFilePath + pos, "clq") == 0) {
		readDIMACS2Text(txtFilePath);
	}
	else {
		printf("Graph file not support\n");
		exit(2);
	}

	if (strlen(binFilePath) == 0) {
		strncpy(binFilePath, txtFilePath, FILELEN);
		binFilePath[pos++] = 'b';
		binFilePath[pos++] = 'i';
		binFilePath[pos++] = 'n';
		binFilePath[pos++] = '\0';
	}

	writeBinaryGraph(binFilePath);
	return 0;
}
