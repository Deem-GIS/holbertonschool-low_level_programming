#include "hash_tables.h"

/**
 * create_hash_node - Creates and initializes a new hash node.
 * @key: The key string to duplicate.
 * @value: The duplicated value string.
 *
 * Return: Pointer to the new node, or NULL on failure.
 */
hash_node_t *create_hash_node(const char *key, char *value)
{
	hash_node_t *node;

	node = malloc(sizeof(hash_node_t));
	if (node == NULL)
		return (NULL);

	node->key = strdup(key);
	if (node->key == NULL)
	{
		free(node);
		return (NULL);
	}

	node->value = value;
	node->next = NULL;

	return (node);
}

/**
 * hash_table_set - Adds or updates an element in a hash table.
 * @ht: The hash table to add or update the key/value in.
 * @key: The key string (cannot be empty).
 * @value: The value associated with the key (must be duplicated).
 *
 * Return: 1 if it succeeded, 0 otherwise.
 */
int hash_table_set(hash_table_t *ht, const char *key, const char *value)
{
	hash_node_t *new_node, *current;
	unsigned long int index;
	char *val_copy;

	if (ht == NULL || key == NULL || *key == '\0' || value == NULL)
		return (0);

	val_copy = strdup(value);
	if (val_copy == NULL)
		return (0);

	index = key_index((const unsigned char *)key, ht->size);
	current = ht->array[index];
	while (current != NULL)
	{
		if (strcmp(current->key, key) == 0)
		{
			free(current->value);
			current->value = val_copy;
			return (1);
		}
		current = current->next;
	}

	new_node = create_hash_node(key, val_copy);
	if (new_node == NULL)
	{
		free(val_copy);
		return (0);
	}

	new_node->next = ht->array[index];
	ht->array[index] = new_node;

	return (1);
}
