/* Simple RAM Filesystem */

#include <kernel.h>

/* Ramfs node */
struct ramfs_node {
    char name[MAX_PATH];
    uint32_t mode;
    uint32_t uid;
    uint32_t gid;
    uint64_t size;
    uint64_t atime;
    uint64_t mtime;
    uint64_t ctime;
    void* data;
    struct ramfs_node* parent;
    struct ramfs_node* children;
    struct ramfs_node* sibling;
};

/* Ramfs private data for vnode */
struct ramfs_vnode_private {
    struct ramfs_node* node;
};

static struct vnode_ops ramfs_vnode_ops;

static int ramfs_read(vnode_t* vnode, void* buf, uint64_t offset, uint64_t size) {
    struct ramfs_vnode_private* priv = vnode->fs_private;
    struct ramfs_node* node = priv->node;
    
    if (!node->data || offset >= node->size) return 0;
    uint64_t to_read = size;
    if (offset + to_read > node->size) to_read = node->size - offset;
    memcpy(buf, (uint8_t*)node->data + offset, to_read);
    return to_read;
}

static int ramfs_write(vnode_t* vnode, const void* buf, uint64_t offset, uint64_t size) {
    struct ramfs_vnode_private* priv = vnode->fs_private;
    struct ramfs_node* node = priv->node;
    
    uint64_t new_size = offset + size;
    if (new_size > node->size) {
        void* new_data = krealloc(node->data, new_size);
        if (!new_data) return -1;
        node->data = new_data;
        node->size = new_size;
        vnode->size = new_size;
    }
    memcpy((uint8_t*)node->data + offset, buf, size);
    return size;
}

static int ramfs_open(vnode_t* vnode, int flags) { return 0; }
static int ramfs_close(vnode_t* vnode) { return 0; }

static int ramfs_readdir(vnode_t* vnode, uint64_t offset, void* buf) {
    struct ramfs_vnode_private* priv = vnode->fs_private;
    struct ramfs_node* node = priv->node;
    struct ramfs_node* child = node->children;
    for (uint64_t i = 0; i < offset && child; i++) child = child->sibling;
    if (!child) return 0;
    
    struct dirent { uint64_t inode; uint8_t type; char name[MAX_PATH]; }* dirent = buf;
    dirent->inode = (uint64_t)child;
    dirent->type = (child->mode & 0xF000) == 0x4000 ? 4 : 8;
    strcpy(dirent->name, child->name);
    return sizeof(struct dirent);
}
static int ramfs_lookup(vnode_t* vnode, const char* name, vnode_t** result) {
    struct ramfs_vnode_private* priv = vnode->fs_private;
    struct ramfs_node* node = priv->node;
    struct ramfs_node* child = node->children;
    while (child) {
        if (strcmp(child->name, name) == 0) {
            vnode_t* child_vnode = vfs_create_vnode(child->name, child->mode, vnode);
            if (!child_vnode) return -1;
            struct ramfs_vnode_private* child_priv = kmalloc(sizeof(struct ramfs_vnode_private));
            child_priv->node = child;
            child_vnode->fs_private = child_priv;
            child_vnode->size = child->size;
            child_vnode->mode = child->mode;
            child_vnode->ops = &ramfs_vnode_ops;
            *result = child_vnode;
            return 0;
        }
        child = child->sibling;
    }
    return -1;
}

static int ramfs_create(vnode_t* vnode, const char* name, uint32_t mode, vnode_t** result) {
    struct ramfs_vnode_private* priv = vnode->fs_private;
    struct ramfs_node* node = priv->node;
    struct ramfs_node* child = kmalloc(sizeof(struct ramfs_node));
    if (!child) return -1;
    memset(child, 0, sizeof(struct ramfs_node));
    strncpy(child->name, name, MAX_PATH - 1);
    child->mode = mode;
    child->parent = node;
    child->sibling = node->children;
    node->children = child;
    
    vnode_t* child_vnode = vfs_create_vnode(name, mode, vnode);
    if (!child_vnode) { kfree(child); return -1; }
    struct ramfs_vnode_private* child_priv = kmalloc(sizeof(struct ramfs_vnode_private));
    child_priv->node = child;
    child_vnode->fs_private = child_priv;
    child_vnode->size = 0;
    child_vnode->mode = mode;
    child_vnode->ops = &ramfs_vnode_ops;
    *result = child_vnode;
    return 0;
}

static int ramfs_unlink(vnode_t* vnode, const char* name) {
    struct ramfs_vnode_private* priv = vnode->fs_private;
    struct ramfs_node* node = priv->node;
    struct ramfs_node** prev = &node->children;
    struct ramfs_node* child = node->children;
    while (child) {
        if (strcmp(child->name, name) == 0) {
            *prev = child->sibling;
            kfree(child->data);
            kfree(child);
            return 0;
        }
        prev = &child->sibling;
        child = child->sibling;
    }
    return -1;
}

static int ramfs_mkdir(vnode_t* vnode, const char* name, uint32_t mode) {
    return ramfs_create(vnode, name, mode | 0x4000, NULL);
}

static int ramfs_rmdir(vnode_t* vnode, const char* name) {
    return ramfs_unlink(vnode, name);
}

static struct vnode_ops ramfs_vnode_ops = {
    .read = ramfs_read,
    .write = ramfs_write,
    .open = ramfs_open,
    .close = ramfs_close,
    .readdir = ramfs_readdir,
    .lookup = ramfs_lookup,
    .create = ramfs_create,
    .unlink = ramfs_unlink,
    .mkdir = ramfs_mkdir,
    .rmdir = ramfs_rmdir,
};
static int ramfs_mount(const char* mount_point, vnode_t** root) {
    struct ramfs_node* root_node = kmalloc(sizeof(struct ramfs_node));
    if (!root_node) return -1;
    memset(root_node, 0, sizeof(struct ramfs_node));
    strcpy(root_node->name, "/");
    root_node->mode = 0x4000 | 0755;
    root_node->size = 0;
    
    vnode_t* root_vnode = vfs_create_vnode("/", root_node->mode, NULL);
    if (!root_vnode) { kfree(root_node); return -1; }
    
    struct ramfs_vnode_private* priv = kmalloc(sizeof(struct ramfs_vnode_private));
    priv->node = root_node;
    root_vnode->fs_private = priv;
    root_vnode->ops = &ramfs_vnode_ops;
    root_vnode->size = 0;
    root_vnode->mode = root_node->mode;
    
    *root = root_vnode;
    return 0;
}

static int ramfs_unmount(vnode_t* root) {
    kfree(root->fs_private);
    kfree(root);
    return 0;
}

static filesystem_t ramfs_fs = {
    .name = "ramfs",
    .root = NULL,
    .mount = ramfs_mount,
    .unmount = ramfs_unmount,
};

void ramfs_init(void) {
    vfs_register_fs(&ramfs_fs);
    kinfo("Ramfs registered");
}