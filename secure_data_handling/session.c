#include <stdlib.h>
#include <string.h>
#include "session.h"

/**
 * session_create - Allocates and initializes a new session on the heap.
 * @id: Session identifier string to duplicate.
 * @uid: User ID associated with the session.
 * @data: Optional payload buffer to copy.
 * @data_len: Length of the payload buffer in bytes.
 *
 * Return: Pointer to the newly created session, or NULL on failure.
 */
session_t *session_create(const char *id, unsigned int uid,
			  const unsigned char *data, size_t data_len)
{
	session_t *s;

	if (!id || (data_len > 0 && !data))
		return (NULL);

	s = (session_t *)malloc(sizeof(*s));
	if (!s)
		return (NULL);

	s->id = strdup(id);
	if (!s->id)
	{
		free(s);
		return (NULL);
	}

	s->uid = uid;
	s->data = NULL;
	s->data_len = 0;

	if (data_len > 0)
	{
		s->data = (unsigned char *)malloc(data_len);
		if (!s->data)
		{
			free(s->id);
			free(s);
			return (NULL);
		}
		memcpy(s->data, data, data_len);
		s->data_len = data_len;
	}

	return (s);
}

/**
 * session_set_data - Safely updates the payload buffer of a session.
 * @s: Pointer to the target session.
 * @data: New payload buffer.
 * @data_len: Length of the new payload in bytes.
 *
 * Return: 1 on success, 0 on failure.
 */
int session_set_data(session_t *s, const unsigned char *data, size_t data_len)
{
	unsigned char *tmp;

	if (!s || (data_len > 0 && !data))
		return (0);

	if (data_len == 0)
	{
		free(s->data);
		s->data = NULL;
		s->data_len = 0;
		return (1);
	}

	tmp = (unsigned char *)realloc(s->data, data_len);
	if (!tmp)
		return (0);

	s->data = tmp;
	memcpy(s->data, data, data_len);
	s->data_len = data_len;
	return (1);
}

/**
 * session_destroy - Frees a session and all of its owned heap allocations.
 * @s: Pointer to the session to destroy.
 */
void session_destroy(session_t *s)
{
	if (!s)
		return;

	free(s->id);
	free(s->data);
	free(s);
}
