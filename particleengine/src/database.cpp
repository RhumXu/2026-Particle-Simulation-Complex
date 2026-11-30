#include"../include/model/database.h"
#include"../include/model/diskpage.h"
#include<fstream>
#include<cstdint>


const char file_magic[9] = "partdb01";
const std::uint32_t file_version = 2;

std::uint64_t database::makekey(int id, int frame)const {
	return(static_cast<std::uint64_t>(static_cast<std::uint32_t>(id)) << 32) | static_cast<std::uint32_t>(frame);
}
//combine and return a 64 bit key for a particle



particle* database::findparticle(int id, int frame) {

	std::uint64_t key = makekey(id, frame);
	auto it = particleindex.find(key);

	if (it == particleindex.end()) {
		return nullptr;

	}
	std::size_t pageid = it->second.pageid;
	std::size_t position = it->second.recordposition;

	return &pages[pageid].records[position];

}
//search and return the pointer of a particle in the array by id and frame


bool database::validateparticle(const particle& p) {

	if (p.id >= 0 && p.frame >= 0 && p.mass > 0) {

		return true;
	}
	return false;

}
//validate a particle

bool database::addparticle(const particle& p)
{
	if (!validateparticle(p)) {
		return false;
	}

	std::uint64_t key = makekey(p.id, p.frame);

	if (particleindex.find(key) != particleindex.end()) {
		return false;
	}

	if (pages.empty() || pages.back().isfull()) {
		addpage();
	}

	std::size_t pageid = pages.size() - 1;

	std::size_t position = pages[pageid].recordcount;

	if (!pages[pageid].addparticle(p)) {
		return false;
	}

	// Update the index
	particleindex[key] = { pageid, position };

	return true;
}
//add a particle to pages

bool database::updateparticle(int id, int frame, double mass, double charge, double x, double y, double z, double vx, double vy, double vz) {

	particle a;
	a.id = id;
	a.frame = frame;
	a.mass = mass;
	a.charge = charge;
	a.x = x;
	a.y = y;
	a.z = z;
	a.vx = vx;
	a.vy = vy;
	a.vz = vz;
	if (!validateparticle(a)) {
		return false;


	}
	
	particle* p = findparticle(id, frame);

	if (p == nullptr) {

		return false;

	}

	p->mass = mass;
	p->charge = charge;
	p->x = x;
	p->y = y;
	p->z = z;
	p->vx = vx;
	p->vy = vy;
	p->vz = vz;

	return true;
}
//update a particle in pages

bool database::deleteparticle(int id, int frame) {
	std::uint64_t key = makekey(id, frame);

	auto it = particleindex.find(key);

	if (it == particleindex.end()) {
		return false;
	}

	std::size_t pageid = it->second.pageid;
	std::size_t position = it->second.recordposition;

	page& targetpage = pages[pageid];

	std::size_t lastposition = targetpage.recordcount - 1;

	if (position != lastposition) {

		particle movedparticle = targetpage.records[lastposition];

		targetpage.records[position] = movedparticle;

		std::uint64_t movedkey =
			makekey(movedparticle.id, movedparticle.frame);

		particleindex[movedkey].recordposition = position;
	}

	targetpage.recordcount--;

	particleindex.erase(it);

	return true;
}
//delete particle from page

bool database::savedatatofile(const std::string& filename) const {

	std::ofstream out(filename, std::ios::binary);

	if (!out.is_open()) {
		return false;
	}

	// Write file header
	out.write(file_magic, sizeof(file_magic) - 1);

	out.write(
		reinterpret_cast<const char*>(&file_version),
		sizeof(file_version)
	);

	// Calculate total number of pages
	std::uint64_t pagecount = pages.size();

	out.write(
		reinterpret_cast<const char*>(&pagecount),
		sizeof(pagecount)
	);

	// Write each page as exactly 4096 bytes
	for (const page& pg : pages) {

		diskpage stored;

		// Convert in-memory page into disk page
		if (!encode_disk_page(pg, stored)) {
			return false;
		}

		// Write the complete disk page
		out.write(
			stored.data.data(),
			DISK_PAGE_SIZE
		);

		if (!out.good()) {
			return false;
		}
	}

	return out.good();
}
//save my particles to a binary file in pages 

bool database::readdatafromfile(const std::string& filename) {

	std::ifstream in(filename, std::ios::binary);

	if (!in.is_open()) {
		return false;
	}

	//Read file magic
	char magic[8];

	if (!in.read(magic, sizeof(magic))) {
		return false;
	}

	if (std::memcmp(magic, file_magic, sizeof(magic)) != 0) {
		return false;
	}

	//Read file version
	std::uint32_t version{};

	if (!in.read(
		reinterpret_cast<char*>(&version),
		sizeof(version))) {
		return false;
	}

	if (version != file_version) {
		return false;
	}

	//Read page count
	std::uint64_t pagecount{};

	if (!in.read(
		reinterpret_cast<char*>(&pagecount),
		sizeof(pagecount))) {
		return false;
	}

	const std::uint64_t maxpagecount = 1000000;

	if (pagecount > maxpagecount) {
		return false;
	}

	//Create temporary storage
	std::vector<page> loadedpages;

	std::unordered_map<std::uint64_t, particlelocation> loadedindex;

	//Read and decode each disk page
	for (std::uint64_t i = 0; i < pagecount; ++i) {

		diskpage stored;

		// Read exactly 4096 bytes
		if (!in.read(
			stored.data.data(),
			DISK_PAGE_SIZE)) {
			return false;
		}

		// Decode disk page into an in-memory page
		page loaded;

		if (!decode_disk_page(stored, loaded)) {
			return false;
		}

		// Check page ID
		if (loaded.pageid != i) {
			return false;
		}

		//Rebuild the particle index
		for (std::size_t j = 0; j < loaded.recordcount; ++j) {

			const particle& p = loaded.records[j];

			if (!validateparticle(p)) {
				return false;
			}

			std::uint64_t key = makekey(p.id, p.frame);

			//Reject duplicate particle keys
			if (loadedindex.find(key) != loadedindex.end()) {
				return false;
			}

			loadedindex[key] = {
				static_cast<std::size_t>(i),
				j
			};
		}

		loadedpages.push_back(std::move(loaded));
	}

	//Reject unexpected trailing data
	if (in.peek() != std::ifstream::traits_type::eof()) {
		return false;
	}

	//Replace existing database only after successful loading
	pages = std::move(loadedpages);

	particleindex = std::move(loadedindex);

	return true;
}
//save data from disk from pages

std::vector<particle> database::getparticlebyframe(int frame) const {

	std::vector<particle> result;

	for (const page& pg : pages) {

		for (std::size_t i = 0; i < pg.recordcount; ++i) {

			const particle& p = pg.records[i];

			if (p.frame == frame) {
				result.push_back(p);
			}
		}
	}

	return result;
}
//return a vector of particles that has a certain frame

std::vector<particle> database::getparticlehistory(int id) const {

	std::vector<particle> result;

	for (const page& pg : pages) {

		for (std::size_t i = 0; i < pg.recordcount; ++i) {

			const particle& p = pg.records[i];

			if (p.id == id) {
				result.push_back(p);
			}
		}
	}

	return result;
}
//return a vector of an id of particles

void database::addpage()
{
	page newpage;

	newpage.pageid = static_cast<std::uint32_t>(pages.size());

	pages.push_back(newpage);
}
//add a page


int database::getparticlecount() const {
	int count = 0;

	for (const page& p : pages) {
		count += static_cast<int>(p.recordcount);
	}

	return count;
}
//return particle count total.














