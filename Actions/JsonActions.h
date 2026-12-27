#ifndef JsonActions_H
#define JsonActions_H

#include <QAction>
#include <QObject>

class JsonActions : public QObject {
  Q_OBJECT
public:
  static JsonActions& GetInst() {
    static JsonActions ins;
    return ins;
  }
  explicit JsonActions(QObject* parent = nullptr);

  // **Submit**
  QAction* _SAVE_CURRENT_CHANGES{nullptr};

  // **Sync cache/file system**
  QAction* _SYNC_NAME_FIELD_FROM_FILENAME{nullptr}, *_SYNC_FILE_NAMES_WITH_NAME_CAST{nullptr};
  QAction* _RELOAD_JSON_FROM_FROM_DISK{nullptr};
  QAction* _EXPORT_CAST_STUDIO_TO_DICTION{nullptr};

  // **Case Control**
  QAction* _CAPITALIZE_FIRST_LETTER_IN_SELECTION{nullptr};
  QAction* _LOWER_ALL_LETTERS_IN_SELECTION{nullptr};

  // **Studio/Cast/Tags Field Operation**
  QAction* _INIT_STUDIO_CAST_FIELD{nullptr};
  QAction* _COMPOSE_NAME_WITH_CAST{nullptr};
  QAction* _EXTRACT_CAST_STUDIO{nullptr};
  QAction* _SORT_DEDUP_CAST{nullptr};
  QAction* _SET_CONTENTS_FIXED{nullptr};
  QAction* _SET_CONTENTS_UNFIXED{nullptr};

  QAction* _UPDATE_DURATION_FIELD{nullptr};
  QAction* _UPDATE_SIZE_FIELD{nullptr};
  QAction* _UPDATE_MD5_FIELD{nullptr};
  QAction* _UPDATE_FULL_MD5_FIELD{nullptr};
  QAction* _UPDATE_JSON_KEY_VALUE_PAIR{nullptr};

  QAction* _STUDIO_FIELD_SET{nullptr};
  QAction* _CLEAR_STUDIO{nullptr};
  QList<QAction*> m_studioOperationList;

  QAction* _CAST_FIELD_SET{nullptr};
  QAction* _CAST_FIELD_APPEND{nullptr};
  QAction* _CAST_FIELD_RMV{nullptr};
  QAction* _CLEAR_CAST{nullptr};
  QList<QAction*> m_castOperationList;

  QAction* _TAGS_FIELD_SET{nullptr};
  QAction* _TAGS_FIELD_APPEND{nullptr};
  QAction* _TAGS_FIELD_RMV{nullptr};
  QAction* _CLEAR_TAGS{nullptr};
  QList<QAction*> m_tagsOperationList;

  QAction* _INFER_CAST_FROM_SELECTION{nullptr};
  QAction* _INFER_CAST_FROM_UPPERCASE_SELECTION{nullptr};

  QAction* _CHECK_SAMPLEMD5_AND_VIDNAME_CONSISTENCY{nullptr};
};

#endif  // JsonActions_H
