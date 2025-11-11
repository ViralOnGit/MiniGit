#include <iostream>
#include <openssl/sha.h>
#include <zlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <cerrno>
#include <cstring>
#include <filesystem>
#include <vector>
#include <string>
#include <fstream>
#include<algorithm>
#include<map>
#include <ctime>
#include <zlib.h>
#include <vector>
#include <stdexcept>
#include <cstring>
#include<set>
#include<unordered_set>


using namespace std;

//to get sha1 of a file
string computeSHA1(const vector<char>& content)
{
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(reinterpret_cast<const unsigned char*>(content.data()), content.size(), hash);
    string sha1Hash;
    for (int i = 0; i < SHA_DIGEST_LENGTH; ++i) {
        sha1Hash += "0123456789abcdef"[hash[i] >> 4];
        sha1Hash += "0123456789abcdef"[hash[i] & 0xf];
    }
    return sha1Hash;
}

// Compress the file content using zlib
vector<char> compressContent(const vector<char>& content) 
{
    // Define the maximum possible compressed size
    uLongf compressedSize = compressBound(content.size());
    vector<char> compressedData(compressedSize);

    // Compress the content
    if (compress(reinterpret_cast<Bytef*>(compressedData.data()), &compressedSize,reinterpret_cast<const Bytef*>(content.data()), content.size()) != Z_OK) 
    {
        throw runtime_error("Error: Compression failed.");
    }
    compressedData.resize(compressedSize);
    return compressedData;
}

std::vector<char> decompressContent(const std::vector<char>& compressedData) {
    // Initialize zlib decompression structures
    z_stream zs;
    memset(&zs, 0, sizeof(zs));

    if (inflateInit(&zs) != Z_OK) {
        throw std::runtime_error("Failed to initialize zlib for decompression");
    }

    // Set the input for decompression (compressed data)
    zs.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(compressedData.data()));
    zs.avail_in = compressedData.size();

    // Prepare a buffer for decompressed output
    int bufferSize = 4096; // A reasonable buffer size (4096 bytes)
    std::vector<char> decompressedData;
    char buffer[bufferSize];

    int ret;
    do {
        zs.next_out = reinterpret_cast<Bytef*>(buffer); // Output buffer
        zs.avail_out = bufferSize;

        ret = inflate(&zs, 0);

        if (ret == Z_OK || ret == Z_STREAM_END) {
            // Append the decompressed chunk to the final decompressedData
            decompressedData.insert(decompressedData.end(), buffer, buffer + (bufferSize - zs.avail_out));
        }

    } while (ret == Z_OK);

    inflateEnd(&zs);

    if (ret != Z_STREAM_END) {
        throw std::runtime_error("Error during zlib decompression");
    }
  

    return decompressedData;
}


void writeBlobObject(string& sha1Hash, const vector<char> &compressedContent) 
{
    if (!filesystem::exists(".mygit/objects/" + sha1Hash.substr(0, 2)))
    {//if directory isnt exist then create the directory
    
        filesystem::create_directory(".mygit/objects/" + sha1Hash.substr(0, 2));
    }
    filesystem::path blobFile = filesystem::path(".mygit/objects/" + sha1Hash.substr(0, 2)) / sha1Hash.substr(2);
    ofstream output(blobFile, ios::binary);
    if (!output.is_open()) 
    {
        throw runtime_error("Error: Could not write blob object");
    }
    output.write(compressedContent.data(), compressedContent.size());
    output.close();
}
vector<char> readFileContent(const string& filename) 
{
    if (!filesystem::exists(filename)) 
    {
        throw runtime_error("Error: File does not exist: " + filename);
    }
    auto filesize = filesystem::file_size(filename);
    vector<char> content(filesize);
    ifstream file(filename, ios::binary);
    if (!file.is_open()) 
    {
        throw runtime_error("Error: Could not open file " + filename);
    }
    file.read(content.data(), filesize);
    file.close();
    return content;
}
void hashObject(string& filename, bool W) 
{
    try 
    {
        vector<char> content = readFileContent(filename);
        string blobHeader = "blob " + to_string(content.size())+" "+'\0';//by git documentation before calculationg sha1hash, 
        //git does add blob then file size then \0 then file's content then it hashes the whole string to sha1 hash
        vector<char> blobContent(blobHeader.begin(), blobHeader.end());
        blobContent.insert(blobContent.end(), content.begin(), content.end());
        string sha1Hash = computeSHA1(blobContent);////we have to calculate sha1 of compressed file
        cout << sha1Hash << endl;
        vector<char> compressedContent = compressContent(blobContent);
        if (W)//if W flag is given
        {
            writeBlobObject(sha1Hash, compressedContent);
            cout<<"Blob object written to repository.\n";
        }
    } 
    catch (const exception& e) 
    {
        cerr<<e.what()<<endl;
    }
}
void catFile(string& sha1Hash,string& flag) 
{
    string objectDir = ".mygit/objects/" + sha1Hash.substr(0, 2); // First 2 chars for folder
    string objectFile = objectDir + "/" + sha1Hash.substr(2);      // Rest of SHA1 for filename
    // cout<<objectFile<<endl;
    if (!filesystem::exists(objectFile)) 
    {
        cerr << "Error: Object not found.\n";
        return;
    }
    // Read the compressed object from the file
    vector<char> compressedContent = readFileContent(objectFile);
    // Decompress the content
    vector<char> decompressedContent = decompressContent(compressedContent);
    // for(int i=0;i<decompressedContent.size();i++)
    // {
    //     cout<<decompressedContent[i];
    // }
    // cout<<endl;
    int i=0,firstspace=0,secondspace;
    for(int i=0;;i++)
    {
        if(decompressedContent[i]==' ' && firstspace==0)//to get type
        {
            firstspace=i;
        }
        else if(decompressedContent[i]==' ' && firstspace!=0)//to get size
        {
            secondspace=i;
            break;
        }
    }
    // cout<<firstspace<<endl;
    // cout<<secondspace<<endl;
    if(flag=="-t")
    {
        for(int i=0;i<firstspace;i++)
        {
            cout<<decompressedContent[i];
        }     
    }
    else if(flag=="-s")
    {
        for(int i=firstspace+1;i<secondspace;i++)
        {
            cout<<decompressedContent[i];
        }
    }
    else if(flag=="-p")
    {
        for(int i=secondspace+1;i<decompressedContent.size();i++)
        {
            cout<<decompressedContent[i];
        }
    }
    // cout<<endl;

}
// Initialize the .mygit repository
void initializeRepository(string& path) 
{
    string mygit_dir = path + "/.mygit";
    struct stat info;//check if already exists
    if (stat(mygit_dir.c_str(), &info) == 0 && (info.st_mode & S_IFDIR))
    {
        cerr << "Error: .mygit repository already exists at " << mygit_dir << ".\n";
        return;
    }
    if (mkdir(mygit_dir.c_str(), 0777) != 0) 
    {
        cerr << "Error creating directory: " << strerror(errno) << "\n";
        return;
    }
    cout << "Initialized empty .mygit repository at " << mygit_dir << ".\n";
    //creating sub-directories
    if (mkdir((mygit_dir + "/objects").c_str(), 0777) != 0) 
    {
        cerr << "Error creating objects directory: " << strerror(errno) << "\n";
        return;
    }
    if (mkdir((mygit_dir + "/refs").c_str(), 0777) != 0) 
    {
        cerr << "Error creating refs directory: " << strerror(errno) << "\n";
        return;
    }

    if (mkdir((mygit_dir + "/logs").c_str(), 0777) != 0) 
    {
        cerr << "Error creating logs directory: " << strerror(errno) << "\n";
        return;
    }
    ofstream headFile(mygit_dir + "/HEAD");
    if (!headFile) {
        cerr << "Error creating HEAD file: " << strerror(errno) << "\n";
        return;
    }
    headFile.close();

}
void writeObject(const string& sha1Hash, const vector<char>& compressedContent) {
    string dir = ".mygit/objects/" + sha1Hash.substr(0, 2);
    filesystem::create_directories(dir);
    ofstream output(dir + "/" + sha1Hash.substr(2), ios::binary);
    if (!output.is_open()) {
        throw runtime_error("Error: Could not write object to repository");
    }
    output.write(compressedContent.data(), compressedContent.size());
    output.close();
}

string getPermissions(const filesystem::path& path) {
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0) {
        throw runtime_error("Could not retrieve file permissions.");
    }

    // Convert the mode to a string representation
    string permissions;
    if (S_ISREG(fileStat.st_mode)) {
        permissions = "100644"; // Regular file
    } else if (S_ISDIR(fileStat.st_mode)) {
        permissions = "40000"; // Directory
    }
    // Add additional file types if necessary
    return permissions;
}

string createTree(const filesystem::path& path) {
    string treeContent;
    for (const auto& entry : filesystem::directory_iterator(path)) {
        string type, hash;
        string filename = entry.path().filename().string();
        
        // Skip .mygit directory
        if (filename == ".mygit") 
        {
            continue;
        }
        string permissions = getPermissions(entry.path());

        if (entry.is_directory()) {
            type = "tree";  // Directory mode
            hash = createTree(entry.path());
        } else if (entry.is_regular_file()) {
            type = "blob"; // Regular file mode
            vector<char> fileContent = readFileContent(entry.path().string());
            // for(int i=0;i<fileContent.size();i++)
            // {
            //     cout<<fileContent[i];
            // }
            string blobHeader = "blob " + to_string(fileContent.size())+" " + '\0';
            vector<char> blob(blobHeader.begin(), blobHeader.end());
            blob.insert(blob.end(), fileContent.begin(), fileContent.end());
            hash = computeSHA1(blob);
            vector<char> compressedBlob = compressContent(blob);
            writeObject(hash, compressedBlob);
        }
        
        // Format: <mode> <space> <filename> <null> <SHA1 in binary>
        treeContent += type +" "+permissions + " " + hash + " " + filename +"\n";
    }

    // Create and write tree object
    string treeHeader = "tree " + to_string(treeContent.size())+" " + '\0';
    vector<char> treeData(treeHeader.begin(), treeHeader.end());
    treeData.insert(treeData.end(), treeContent.begin(), treeContent.end());
    
    string sha1Hash = computeSHA1(treeData);
    vector<char> compressedTree = compressContent(treeData);
    writeObject(sha1Hash, compressedTree);

    return sha1Hash;
}
void writeTree() {
    try {
        // cout<<filesystem::current_path<<endl;
        string sha1Hash = createTree(filesystem::current_path());
        cout << sha1Hash << endl;
    } catch (const exception& e) {
        cerr << e.what() << endl;
    }
}
void readTreeObject(const string& sha1Hash,bool nameonly) {
    string objectDir = ".mygit/objects/" + sha1Hash.substr(0, 2); // First 2 chars for folder
    string objectFile = objectDir + "/" + sha1Hash.substr(2);      // Rest of SHA1 for filename
    // cout<<"Hii"<<endl;
    // cout<<objectFile<<endl;
    if (!filesystem::exists(objectFile)) {
        throw runtime_error("Error: Tree object not found.");
    }

    // Read the compressed object from the file
    vector<char> compressedContent = readFileContent(objectFile);
    // Decompress the content
    vector<char> decompressedContent = decompressContent(compressedContent);
    // for(int i=0;i<decompressedContent.size();i++)
    // {
    //     cout<<decompressedContent[i];

    // }
     int i=0,firstspace=0,secondspace;
    for(int i=0;;i++)
    {
        if(decompressedContent[i]==' ' && firstspace==0)//to get type
        {
            firstspace=i;
        }
        else if(decompressedContent[i]=='\0' && firstspace!=0)//to get size
        {
            secondspace=i;
            break;
        }
    }
    if(!nameonly)
    {
        for(int i=secondspace+1;i<decompressedContent.size();i++)
        {
            // if(decompressedContent[i]=='\n')
            // {
            //     cout<<"i is"<<i<<endl;
            // }

            cout<<decompressedContent[i];
        }
    }
    else
    {
        for(int i=secondspace+1;i<decompressedContent.size();i++)
        {
            if(decompressedContent[i]=='\n')
            {
                string forname=" ";
                for(int j=i-1;decompressedContent[j]!=' ';j--)
                {
                    
                        forname+=decompressedContent[j];    
                }
                reverse(forname.begin(),forname.end());
                cout<<forname<<endl;
            }
        }
    }   
}
void displayTreeEntries(const vector<string>& entries, bool nameOnly) {
    for (const auto& entry : entries) {
        stringstream ss(entry);
        string mode, type, hash, name;

        // Read mode, type, hash, and name from the entry
        ss >> mode >> type >> hash;
        getline(ss, name); // The rest is the name

        if (nameOnly) {
            // Just print the name
            cout << name << endl;
        } else {
            // Print detailed information
            cout << mode << "\t" << type << "\t" << hash << "\t" << name << endl;
        }
    }
}

void lsTree(int argc, char* argv[]) 
{
    if (argc < 3) 
    {
        cerr << "Usage: ./mygit ls-tree [--name-only] <tree_sha>\n";
        return;
    }
    bool nameOnly = false;
    string sha1Hash;
    // Check for --name-only flag
    if (string(argv[2]) == "--name-only") 
    {
        nameOnly = true;
        if (argc != 4) 
        {
            cerr << "Usage: ./mygit ls-tree --name-only <tree_sha>\n";
            return;
        }
        sha1Hash = argv[3];
    } 
    else 
    {
        sha1Hash = argv[2];
    }
    try 
    {
        readTreeObject(sha1Hash,nameOnly);
        // displayTreeEntries(entries, nameOnly);
    } 
    catch (const exception& e) 
    {
        cerr << e.what() << endl;
    }
}
struct indexdetails 
{
    string path;
    string sha1;
    string permissions;
    time_t lastModified;
};
bool dotmygitpresent(const filesystem::path& path)
//if .mygit found in some path then we will ignore that path as we have to ignore the ./mygit directory completely
{
    if(path.string().find(".mygit")==string::npos)
    {
        return 0;
    }
    return 1;
}
bool shouldIgnoreFile(const filesystem::path& path) 
{
    // cout <<"Current Checking path: "<< path<<endl; //debugging
    if (path.filename() == "mygit") 
    {
        return true;
    }

    if (dotmygitpresent(path)) 
    {
        return true;
    }
    string extension = path.extension().string();//extracts file type
    vector<string> ignoreExtensions= //we have to stop the files with these extentions getting into index file
    {
        ".exe", ".o", ".out", ".a", ".so", ".dll",
        ".class", ".pyc",".cpp", ".pyo", ".pyd"
    };
    for(int i=0;i<ignoreExtensions.size();i++)
    {
        if(ignoreExtensions[i]==extension)
        {
            return 1;
        }    
    }
    return 0;
}
void addFileToIndex(const string& filepath, map<string, indexdetails>& index) 
{
    if (!filesystem::exists(filepath)) 
    {
        cerr << "Error: File does not exist: " << filepath << endl;
        return;
    }
    if (shouldIgnoreFile(filepath)) 
    {
        return;
    }
    try 
    {
        //creating nd writing blob object for the new/existing file
        vector<char> content = readFileContent(filepath);
        string blobHeader = "blob " + to_string(content.size()) + " " + '\0';
        vector<char> blobContent(blobHeader.begin(), blobHeader.end());
        blobContent.insert(blobContent.end(), content.begin(), content.end());
        string sha1Hash = computeSHA1(blobContent);
        vector<char> compressedContent = compressContent(blobContent);
        writeBlobObject(sha1Hash, compressedContent);
        
        indexdetails entry;
        entry.path=filepath;
        entry.sha1=sha1Hash;
        entry.permissions=getPermissions(filepath);
        
        struct stat st;
        if (stat(filepath.c_str(), &st) == 0) 
        {
            entry.lastModified = st.st_mtime;
        }
        index[filepath] = entry;//add to index
        
        cout << "Added '" << filepath << "' to index" << endl;
    } 
    catch (const exception& e) 
    {
        cerr << "Error adding file " << filepath << ": " << e.what() << endl;
    }
}
void addCommand(int argc, char* argv[]) 
{
    if (argc < 3)
    {
        cerr << "Usage: ./mygit add <file1> [file2 ...] or ./mygit add ." << endl;
        return;
    }

    try 
    {
        // Read current index
        map<string, indexdetails> readfromindexfile;//map to store index entries from index file to return while reading the indexes
        ifstream readindexfile(".mygit/index", ios::binary);
        string line;
        while (getline(readindexfile, line))//reading the index file line by line
        {
            if (line.empty()) 
            {
                continue;
            }   
            istringstream iss(line);
            indexdetails entry;
            string path;
            iss>>entry.permissions>>entry.sha1>>path;
            entry.path=path;
            struct stat st;
            if (stat(path.c_str(), &st) == 0) 
            {
                entry.lastModified = st.st_mtime;
            }
            readfromindexfile[path] = entry;
        }
        readindexfile.close();
        for (auto it = readfromindexfile.begin(); it != readfromindexfile.end(); )//if i deleted some file after one git add . 
        //then after second add . it should get removed from the index file
        {
            if (!filesystem::exists(it->first)) 
            {
                it = readfromindexfile.erase(it);
            } 
            else 
            {
                ++it;
            }
        }

        for (int i = 2;i<argc;i++) 
        {
            string path = argv[i];
            if(!filesystem::is_regular_file(path))
            {
                for (const auto& entry : filesystem::recursive_directory_iterator(path))
                {
                    // Skip ignored files   
                    if (shouldIgnoreFile(entry.path())) 
                    {
                        continue;
                    }
                    if(entry.is_directory())
                    {
                        continue;
                    } 
                    if (entry.is_regular_file()) 
                    {
                        addFileToIndex(entry.path().string(), readfromindexfile);
                    }
                }
            }
            else
            {
                addFileToIndex(path, readfromindexfile);
            }
        }
        ofstream writeindexfile(".mygit/index", ios::binary); 

        for (const auto& entry : readfromindexfile) 
        {
            writeindexfile << entry.second.permissions << " " << entry.second.sha1 << " " << entry.second.path << "\n";
        }

        writeindexfile.close();     
    } 
    catch (const exception& e) 
    {
        cerr << "Error: " << e.what() << endl;
    }
}

struct commitdetails 
{
    string treeHash;
    string message;
    string author;
    string committer;
    time_t timestamp;
    string parentHash;
};
string createCommitTree(map<string, indexdetails>& indexEntries) 
{
    string treeContent;

    for (auto& [path, entry] : indexEntries)//map with path as key and entries as values 
    {
        string type = "blob";//as all entries inside index file is blob only
        string permissions = entry.permissions;
        string hash = entry.sha1;
        string filename = filesystem::path(path).filename().string();
        treeContent += type + " " + permissions + " " + hash + " " + filename + "\n";
    }
    string treeHeader = "tree " + to_string(treeContent.size()) + " " + '\0';
    vector<char> treeData(treeHeader.begin(), treeHeader.end());
    treeData.insert(treeData.end(), treeContent.begin(), treeContent.end());
    string sha1 = computeSHA1(treeData);
    vector<char> compressedTree = compressContent(treeData);
    writeObject(sha1, compressedTree);//writing the compressed content always.
    return sha1;
}
string createCommitObject(commitdetails& commit) 
{
    // string commitContent = "commit ";//as the object will be commit object
    string commitContent="";
        string contentBody = "tree " + commit.treeHash + "\n";
        if (!commit.parentHash.empty()) 
        {
            contentBody += "parent " + commit.parentHash + "\n";
        }
    
    contentBody += "author " + commit.author + " " + to_string(commit.timestamp) + "\n";
    contentBody += "committer " + commit.committer + " " + to_string(commit.timestamp) + "\n";
    contentBody += "\n" + commit.message;
    commitContent +=contentBody;

    vector<char> commitData(commitContent.begin(), commitContent.end());
    string commitHash = computeSHA1(commitData);

    vector<char> compressedCommit = compressContent(commitData);
    writeObject(commitHash, compressedCommit);
    return commitHash;
}
void commitCommand(int argc, char* argv[]) 
{
    try 
    {
        // Read the current index entries
        map<string, indexdetails> readfromindexfile;
        ifstream readindexfile(".mygit/index", ios::binary);
        string line;
        while (getline(readindexfile, line))//reading the index file line by line
        {
            if (line.empty()) 
            {
                continue;
            }   
            istringstream iss(line);
            indexdetails entry;
            string path;
            iss>>entry.permissions>>entry.sha1>>path;
            entry.path=path;
            struct stat st;
            if (stat(path.c_str(), &st) == 0) 
            {
                entry.lastModified = st.st_mtime;
            }
            readfromindexfile[path] = entry;
        }
        readindexfile.close();
        string treeHash = createCommitTree(readfromindexfile);//creating commit tree reading data from index file
        commitdetails commit;
        commit.treeHash = treeHash;//current commit hash
        commit.timestamp = time(nullptr);
        commit.author = "Viral Shah <viral872002@gmail.com>";
        commit.committer = "Viral Shah <viral872002@gmail.com>";

        if (argc ==4 && string(argv[2]) == "-m") 
        {
            // User provided a commit message
            commit.message = argv[3];
        } 
        else if(argc==2 &&string(argv[1])=="commit")
        {
            // Use a default commit message
            commit.message = "Commit without a message";
        }
        else
        {
            cerr << "Usage: ./mygit commit -m \"Commit message\"" << endl;
            return;
        }
        string currentHead;
        ifstream readheadfile(".mygit/HEAD");
        if (readheadfile.is_open()) 
        {
            getline(readheadfile, currentHead);
            commit.parentHash = currentHead;
        }
        readheadfile.close();
        string newCommitHash = createCommitObject(commit);
        ofstream writeheadfile(".mygit/HEAD", ios::trunc);//updating the new hash in head file after committing
        writeheadfile << newCommitHash << "\n";
        writeheadfile.close();
        cout<<newCommitHash << endl;
    } 
    catch (const exception& e) 
    {
        cerr << "Error: " << e.what() << endl;
    }
}
commitdetails readCommitObject(const string& commitHash) 
{
    string objectDir = ".mygit/objects/" + commitHash.substr(0, 2);
    
    if (!filesystem::exists(objectDir + "/" + commitHash.substr(2)))
    {
        throw runtime_error("Commit not found: " + commitHash);
    }
    vector<char> compressedContent = readFileContent(objectDir + "/" + commitHash.substr(2));
    vector<char> decompressedContent = decompressContent(compressedContent);
    string content(decompressedContent.begin(), decompressedContent.end());
    
    // Parse the commit object
    commitdetails commit;
    istringstream contentStream(content);
    string line;
    bool isReadingMessage = false;
    
    while (getline(contentStream, line, '\n')) 
    {
        if (line.empty() && !isReadingMessage) {
            isReadingMessage = true;
            continue;
        }
        
        if (isReadingMessage) {
            commit.message += line + "\n";
            continue;
        }

        // Skip the initial "commit size" header
        if (line.find("commit") == 0 && line.find('\0') != string::npos) 
        {
            continue;
        }
        
        if (line.rfind("tree ", 0) == 0) 
        {
            commit.treeHash = line.substr(5);
        } 
        else if (line.rfind("parent ", 0) == 0) 
        {
            commit.parentHash = line.substr(7);
        } 
        else if (line.rfind("author ", 0) == 0) 
        {
            size_t timestampPos = line.find_last_of(" ");
            commit.author = line.substr(7, timestampPos - 7);
            commit.timestamp = stoll(line.substr(timestampPos + 1));
        } 
        else if (line.rfind("committer ", 0) == 0) 
        {
            size_t timestampPos = line.find_last_of(" ");
            commit.committer = line.substr(10, timestampPos - 10);
        }
    }
    return commit;
}

void logCommand() 
{
    try 
    {
        // Read current HEAD
        string currentCommit;
        ifstream headFile(".mygit/HEAD");
        if (!headFile.is_open()) 
        {
            throw runtime_error("Could not open HEAD file");
        }
        getline(headFile, currentCommit);
        headFile.close();

        if (currentCommit.empty()) 
        {
            cout << "No commits yet." << endl;
            return;
        }

        // Traverse commit history
        while (!currentCommit.empty()) 
        {
            commitdetails commit = readCommitObject(currentCommit);

            // Format and display commit information
            cout <<"Current Commit Hash: " <<currentCommit <<endl; 
            if (!commit.parentHash.empty()) 
            {
                cout << "Parent Commit Hash: " << commit.parentHash << endl;
            }
            else
            {
                cout<< "Parent Commit Hash: NULL"<<endl; 
            } 
            cout<<"Committer:" <<commit.committer<<endl;
            cout << "Author: " << commit.author << endl;
            char timeBuffer[30];
            struct tm* timeinfo = localtime(&commit.timestamp);
            strftime(timeBuffer, sizeof(timeBuffer), "%a %b %d %H:%M:%S %Y", timeinfo);
            cout << "Date:   " << timeBuffer << endl;
            istringstream messageStream(commit.message);
            string messageLine;
            while (getline(messageStream, messageLine)) {
                cout << "Message: " << messageLine << endl;
            }
            cout<<endl;
            currentCommit = commit.parentHash;
        }
    } 
    catch (const exception& e) 
    {
        cerr << "Error: " << e.what() << endl;
    }
}
vector<char> readObject(const string& sha1Hash) {
    string dir = ".mygit/objects/" + sha1Hash.substr(0, 2);
    string filePath = dir + "/" + sha1Hash.substr(2);
    // cout<<filePath<<endl;
    ifstream input(filePath, ios::binary);
    if (!input.is_open()) {
        throw runtime_error("Error: Could not open object file.");
    }
    
    // Read compressed content
    vector<char> compressedContent((istreambuf_iterator<char>(input)), {});
    input.close();
    
    // Decompress content
    return decompressContent(compressedContent);
}



void restoreTree(const string& treeHash, const filesystem::path& currentDir, unordered_set<string>& commitFiles) 
{
    vector<char> treeData = readObject(treeHash);
    // Skip the tree object header to get to content
    size_t contentStart = 0;
    for (size_t i = 0; i < treeData.size(); i++) {
        if (treeData[i] == '\0') {
            contentStart = i + 1;
            break;
        }
    }
    string treeContent(treeData.begin() + contentStart, treeData.end());
    
    istringstream stream(treeContent);
    string type, permissions, hash, filename;

    while (stream >> type >> permissions >> hash >> filename) 
    {
        filesystem::path newPath = currentDir / filename;
        commitFiles.insert(filename);

        // Always try to create/restore the file regardless of its current state
        if (type == "tree") 
        {
            // Ensure directory exists
            filesystem::create_directories(newPath);
            restoreTree(hash, newPath, commitFiles);
        } 
        else if (type == "blob") 
        {
            // Always recreate the file, even if it exists
            vector<char> fileContent = readObject(hash);
            
            // Find the actual content start (after blob header)
            size_t blobContentStart = 0;
            for (size_t i = 0; i < fileContent.size(); i++) {
                if (fileContent[i] == '\0') {
                    blobContentStart = i + 1;
                    break;
                }
            }

            // Create parent directories if they don't exist
            if (!filesystem::exists(newPath.parent_path())) {
                filesystem::create_directories(newPath.parent_path());
            }

            // Write the file content, overwriting if it exists
            ofstream output(newPath, ios::binary | ios::trunc);
            if (!output.is_open()) {
                throw runtime_error("Failed to create file: " + newPath.string());
            }
            output.write(fileContent.data() + blobContentStart, fileContent.size() - blobContentStart);
            output.close();

            // Set permissions
            filesystem::permissions(newPath, filesystem::perms::owner_read | filesystem::perms::owner_write);
        }
    }
}

void clearCurrentDirectory(const unordered_set<string>& commitFiles) 
{
    for (const auto& entry : filesystem::directory_iterator(filesystem::current_path())) 
    {
        string filename = entry.path().filename().string();
        if (filename == ".mygit" || entry.path().extension() == ".cpp" || filename == "mygit")
        {
            continue;
        }
        if (commitFiles.find(filename) == commitFiles.end()) 
        {
            filesystem::remove_all(entry.path());
        }
    }
}

void checkoutCommand(const string& commitHash)
{
    try 
    {
        // Read commit object
        vector<char> commitData = readObject(commitHash);
        string commitContent(commitData.begin(), commitData.end());
        
        // Find tree hash in commit content
        istringstream commitStream(commitContent);
        string line, treeHash;
        while (getline(commitStream, line)) {
            if (line.find("tree ") == 0) {
                treeHash = line.substr(5);
                break;
            }
        }
        
        if (treeHash.empty()) {
            throw runtime_error("Error: Tree hash not found in commit.");
        }
        
        unordered_set<string> commitFiles;
        
        // First get the list of files that should exist
        restoreTree(treeHash, filesystem::current_path(), commitFiles);
        
        // Remove files that shouldn't be there
        clearCurrentDirectory(commitFiles);
        
        // Force restore all files from the commit
        commitFiles.clear();  // Clear the set to ensure fresh restore
        restoreTree(treeHash, filesystem::current_path(), commitFiles);

        cout << "Checked out commit: " << commitHash << endl;
    } catch (const exception& e) {
        cerr << "Error during checkout: " << e.what() << endl;
    }
}

// Helper function to collect file paths in a commit tree




int main(int argc, char* argv[]) 
{
    if (argc < 2) 
    {
        cerr << "Usage: ./mygit <command> [options]\n";
        return 1;
    }
    string command = argv[1];
    if (command == "init") 
    {
        // ./mygit init [path]
        string path = ".";
        if (argc == 3) 
        {
            path = argv[2];
        }
        initializeRepository(path);
    } 
    else if (command == "hash-object") 
    {
        bool W= false;
        string filename;

        if (argc == 4 && string(argv[2]) == "-w") 
        {
            W = true;
            filename = argv[3];
        } 
        else if (argc == 3) 
        {
            filename = argv[2];
        } 
        else 
        {
            cerr << "Usage: ./mygit hash-object [-w] <filename>\n";
            return 1;
        }
        hashObject(filename, W);
    }
    else if (command == "cat-file") 
    {
        if (argc == 4) 
        {
            string flag = argv[2];
            string sha1Hash = argv[3];

            if (sha1Hash.length() != 40) 
            {
                cerr << "Error: Invalid SHA1 hash.\n";
                return 1;
            }

            catFile(sha1Hash, flag); // Call the function to handle the cat-file logic
        } 
        else 
        {
            cerr << "Usage: ./mygit cat-file <flag> <sha1_hash>\n";
            return 1;
        }
    }
    else if(command == "write-tree") 
    {
        writeTree();
    }
    else if (command == "ls-tree") 
    {
        lsTree(argc, argv);
    }
    else if (command == "add") 
    {
        addCommand(argc, argv);
    }
    else if (command == "commit") 
    {
        commitCommand(argc, argv);
    }
    else if (command == "log") 
    {
        logCommand();
    }
    else if(command=="checkout")
    {
        checkoutCommand(argv[2]);
    }
    else 
    {
        cerr << "Unknown command: " << command << "\n";
        return 1;
    }
    return 0;
}
