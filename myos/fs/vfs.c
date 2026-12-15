/* Virtual Filesystem (VFS) */

#include <kernel.h>

static filesystem_t* filesystems = NULL;
static vnode_t* root_vnode = NULL;
static int next_fd = 3;  /* 0,1,2 reserved for stdin,stdout,stderr */

static fd_t* fd_table[MAX_OPEN_FILES];

/* VFS operations */
int vfs_mount(const char* fs_name, const char* mount_point, vnode_t** root) {
    filesystem_t* fs = filesystems;
    while (fs) {
        if (strcmp(fs->name, fs_name) == 0) {
            return fs->mount(mount_point, root);
        }
        fs = fs->next;
    }
    return -1;
}

int vfs_register_fs(filesystem_t* fs) {
    fs->next = filesystems;
    filesystems = fs;
    kinfo("Registered filesystem: %s", fs->name);
    return 0;
}

vnode_t* vfs_create_vnode(const char* name, uint32_t mode, vnode_t* parent) {
    vnode_t* vnode = (vnode_t*)kmalloc(sizeof(vnode_t));
    if (!vnode) return NULL;
    
    memset(vnode, 0, sizeof(vnode_t));
    strncpy(vnode->name, name, MAX_PATH - 1);
    vnode->mode = mode;
    vnode->parent = parent;
    vnode->inode = 0;  /* Assigned by filesystem */
    
    if (parent) {
        vnode->next = parent->children;
        parent->children = vnode;
    }
    
    return vnode;
}

int vfs_open(vnode_t* vnode, int flags) {
    if (vnode->ops && vnode->ops->open) {
        return vnode->ops->open(vnode, flags);
    }
    return 0;
}

int vfs_close(vnode_t* vnode) {
    if (vnode->ops && vnode->ops->close) {
        return vnode->ops->close(vnode);
    }
    return 0;
}

int vfs_read(vnode_t* vnode, void* buf, uint64_t offset, uint64_t size) {
    if (vnode->ops && vnode->ops->read) {
        return vnode->ops->read(vnode, buf, offset, size);
    }
    return -1;
}

int vfs_write(vnode_t* vnode, const void* buf, uint64_t offset, uint64_t size) {
    if (vnode->ops && vnode->ops->write) {
        return vnode->ops->write(vnode, buf, offset, size);
    }
    return -1;
}

int vfs_readdir(vnode_t* vnode, uint64_t offset, void* buf) {
    if (vnode->ops && vnode->ops->readdir) {
        return vnode->ops->readdir(vnode, offset, buf);
    }
    return -1;
}

vnode_t* vfs_lookup(vnode_t* dir, const char* name) {
    if (dir->ops && dir->ops->lookup) {
        vnode_t* result = NULL;
        int ret = dir->ops->lookup(dir, name, &result);
        return ret == 0 ? result : NULL;
    }
    return NULL;
}

vnode_t* vfs_path_lookup(const char* path) {
    if (!path || *path == '\0') return NULL;
    
    vnode_t* current = root_vnode;
    if (!current) return NULL;
    
    if (*path == '/') path++;
    
    char name[MAX_PATH];
    while (*path) {
        size_t i = 0;
        while (*path && *path != '/' && i < MAX_PATH - 1) {
            name[i++] = *path++;
        }
        name[i] = '\0';
        
        if (i == 0) {
            if (*path == '/') { path++; continue; }
            break;
        }
        
        vnode_t* next = vfs_lookup(current, name);
        if (!next) return NULL;
        
        current = next;
        
        if (*path == '/') path++;
    }
    
    return current;
}

int vfs_open_path(const char* path, int flags) {
    vnode_t* vnode = vfs_path_lookup(path);
    if (!vnode) return -1;
    
    fd_t* fd = (fd_t*)kmalloc(sizeof(fd_t));
    if (!fd) return -1;
    
    fd->fd_num = next_fd++;
    fd->vnode = vnode;
    fd->offset = 0;
    fd->flags = flags;
    fd->next = NULL;
    
    for (int i = 3; i < MAX_OPEN_FILES; i++) {
        if (!fd_table[i]) {
            fd_table[i] = fd;
            return fd->fd_num;
        }
    }
    
    kfree(fd);
    return -1;
}

int vfs_close_fd(int fd_num) {
    if (fd_num < 3 || fd_num >= MAX_OPEN_FILES) return -1;
    fd_t* fd = fd_table[fd_num];
    if (!fd) return -1;
    
    vfs_close(fd->vnode);
    fd_table[fd_num] = NULL;
    kfree(fd);
    return 0;
}

int vfs_read_fd(int fd_num, void* buf, size_t count) {
    if (fd_num < 0 || fd_num >= MAX_OPEN_FILES) return -1;
    fd_t* fd = fd_table[fd_num];
    if (!fd) return -1;
    
    int ret = vfs_read(fd->vnode, buf, fd->offset, count);
    if (ret > 0) fd->offset += ret;
    return ret;
}

int vfs_write_fd(int fd_num, const void* buf, size_t count) {
    if (fd_num < 0 || fd_num >= MAX_OPEN_FILES) return -1;
    fd_t* fd = fd_table[fd_num];
    if (!fd) return -1;
    
    int ret = vfs_write(fd->vnode, buf, fd->offset, count);
    if (ret > 0) fd->offset += ret;
    return ret;
}

int vfs_seek_fd(int fd_num, uint64_t offset, int whence) {
    if (fd_num < 0 || fd_num >= MAX_OPEN_FILES) return -1;
    fd_t* fd = fd_table[fd_num];
    if (!fd) return -1;
    
    switch (whence) {
        case 0: fd->offset = offset; break;
        case 1: fd->offset += offset; break;
        case 2: fd->offset = fd->vnode->size + offset; break;
        default: return -1;
    }
    return 0;
}

void fs_init(void) {
    kinfo("Initializing VFS...");
    /* Filesystems will register themselves */
    kinfo("VFS initialized");
}

vnode_t* vfs_get_root(void) {
    return root_vnode;
}

void vfs_set_root(vnode_t* root) {
    root_vnode = root;
}